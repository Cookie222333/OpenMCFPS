#include "net_client.h"

#include <stdio.h>
#include <string.h>
#include "netutil.h"

#define Q_SNAP_CAP  16
#define Q_EVT_CAP   32
#define DELAY_CAP   64
#define DELAY_MAXSZ 640

typedef struct { int used; uint32_t due_ms; size_t len; uint8_t data[DELAY_MAXSZ]; } DelayedPkt;

static ENetHost *host; static ENetPeer *server;
static NetState state = NET_OFFLINE;
static int player_id = -1;
static char my_name[NAME_LEN], status[64] = "Offline";
static NetRosterEntry roster[MAX_PLAYERS];
static NetStats stats;

static MsgWelcome  pending_welcome; static int has_welcome;
static MsgSnapshot q_snap[Q_SNAP_CAP]; static int qs_h, qs_c;
static MsgShot     q_shot[Q_EVT_CAP];  static int qsh_h, qsh_c;
static MsgKill     q_kill[Q_EVT_CAP];  static int qk_h, qk_c;
static MsgMatch    q_match[Q_EVT_CAP]; static int qm_h, qm_c;
static MsgRound    q_round[Q_EVT_CAP]; static int qr_h, qr_c;
static DelayedPkt  tx_delay[DELAY_CAP], rx_delay[DELAY_CAP];
static uint32_t    sim_rng = 0x51A7u, tx_acc, rx_acc, bw_ms, ping_ms_last;

static int sim_drop(void) {
    if (stats.sim_loss_pct <= 0) return 0;
    sim_rng = sim_rng * 1664525u + 1013904223u;
    return (int)((sim_rng >> 16) % 100u) < stats.sim_loss_pct;
}
static void delay_push(DelayedPkt *arr, const void *d, size_t len, uint32_t dms) {
    if (len > DELAY_MAXSZ) return;
    uint32_t due = enet_time_get() + dms;
    for (int i = 0; i < DELAY_CAP; i++) if (!arr[i].used) {
        arr[i].used = 1; arr[i].due_ms = due; arr[i].len = len; memcpy(arr[i].data, d, len); return;
    }
}
static void clear_queues(void) {
    has_welcome = qs_h = qs_c = qsh_h = qsh_c = qk_h = qk_c = qm_h = qm_c = qr_h = qr_c = 0;
    memset(roster, 0, sizeof roster); memset(tx_delay, 0, sizeof tx_delay); memset(rx_delay, 0, sizeof rx_delay);
}

int net_init(void) { return enet_initialize(); }
void net_set_sim(int lag_ms, int loss_pct) {
    stats.sim_lag_ms = lag_ms < 0 ? 0 : (lag_ms > 400 ? 400 : lag_ms);
    stats.sim_loss_pct = loss_pct < 0 ? 0 : (loss_pct > 30 ? 30 : loss_pct);
}

void net_connect(const char *hostname, int port, const char *name) {
    net_disconnect(); clear_queues();
    if (!host) host = enet_host_create(NULL, 1, CH_COUNT, 0, 0);
    ENetAddress addr;
    if (!host || enet_address_set_host(&addr, hostname) != 0) {
        state = NET_FAILED; snprintf(status, sizeof status, "Bad address: %s", hostname); return;
    }
    addr.port = (enet_uint16)port;
    memset(my_name, 0, sizeof my_name);
    snprintf(my_name, NAME_LEN, "%s", (name && name[0]) ? name : "Steve");
    server = enet_host_connect(host, &addr, CH_COUNT, 0);
    if (server) enet_peer_timeout(server, 16, 4000, 8000);
    state = server ? NET_CONNECTING : NET_FAILED;
    snprintf(status, sizeof status, "Connecting %s:%d ...", hostname, port);
    bw_ms = ping_ms_last = enet_time_get();
}

void net_disconnect(void) {
    if (server) { enet_peer_disconnect_now(server, 0); server = NULL; }
    state = NET_OFFLINE; player_id = -1; snprintf(status, sizeof status, "Offline"); clear_queues();
}

static void dispatch_rx(const uint8_t *d, size_t len) {
    if (len < 2) return;
    switch (d[0]) {
    case MSG_WELCOME:
        if (len >= sizeof(MsgWelcome)) {
            memcpy(&pending_welcome, d, sizeof pending_welcome);
            has_welcome = 1; player_id = pending_welcome.player_id; state = NET_CONNECTED;
            snprintf(status, sizeof status, "Connected #%d", player_id);
        } break;
    case MSG_REJECT:
        state = NET_FAILED; snprintf(status, sizeof status, "Rejected (%s)", d[1] == REJECT_FULL ? "full" : "version"); break;
    case MSG_PLAYER_INFO:
        if (len >= sizeof(MsgPlayerInfo)) {
            MsgPlayerInfo pi; memcpy(&pi, d, sizeof pi);
            if (pi.id < MAX_PLAYERS) {
                roster[pi.id].active = pi.active; roster[pi.id].is_bot = pi.is_bot; roster[pi.id].team = pi.team;
                memcpy(roster[pi.id].name, pi.name, NAME_LEN); roster[pi.id].name[NAME_LEN - 1] = 0;
            }
        } break;
    case MSG_SNAPSHOT:
        if (len >= offsetof(MsgSnapshot, players)) {
            MsgSnapshot sn; memset(&sn, 0, sizeof sn);
            memcpy(&sn, d, len < sizeof sn ? len : sizeof sn);
            if (sn.player_count > MAX_PLAYERS) sn.player_count = MAX_PLAYERS;
            if (qs_c == Q_SNAP_CAP) { qs_h = (qs_h + 1) % Q_SNAP_CAP; qs_c--; }
            q_snap[(qs_h + qs_c++) % Q_SNAP_CAP] = sn;
        } break;
    case MSG_SHOT:
        if (len >= sizeof(MsgShot)) {
            MsgShot sh; memcpy(&sh, d, sizeof sh);
            if (qsh_c == Q_EVT_CAP) { qsh_h = (qsh_h + 1) % Q_EVT_CAP; qsh_c--; }
            q_shot[(qsh_h + qsh_c++) % Q_EVT_CAP] = sh;
        } break;
    case MSG_KILL:
        if (len >= sizeof(MsgKill)) {
            MsgKill kl; memcpy(&kl, d, sizeof kl);
            if (qk_c == Q_EVT_CAP) { qk_h = (qk_h + 1) % Q_EVT_CAP; qk_c--; }
            q_kill[(qk_h + qk_c++) % Q_EVT_CAP] = kl;
        } break;
    case MSG_MATCH:
        if (len >= sizeof(MsgMatch)) {
            MsgMatch m; memcpy(&m, d, sizeof m);
            if (qm_c == Q_EVT_CAP) { qm_h = (qm_h + 1) % Q_EVT_CAP; qm_c--; }
            q_match[(qm_h + qm_c++) % Q_EVT_CAP] = m;
        } break;
    case MSG_ROUND:
        if (len >= sizeof(MsgRound)) {
            MsgRound r; memcpy(&r, d, sizeof r);
            if (qr_c == Q_EVT_CAP) { qr_h = (qr_h + 1) % Q_EVT_CAP; qr_c--; }
            q_round[(qr_h + qr_c++) % Q_EVT_CAP] = r;
        } break;
    case MSG_PONG:
        if (len >= sizeof(MsgPing)) { MsgPing p; memcpy(&p, d, sizeof p); stats.ping_ms = (int)(enet_time_get() - p.client_ms); } break;
    default: break;
    }
}

void net_send_input(const MsgInput *in) {
    if (!server || state != NET_CONNECTED || sim_drop()) return;
    if (stats.sim_lag_ms > 0) { delay_push(tx_delay, in, sizeof *in, (uint32_t)(stats.sim_lag_ms / 2)); return; }
    net_send(server, in, sizeof *in, 0); tx_acc += (uint32_t)sizeof *in;
}

void net_send_loadout(uint8_t primary, uint8_t secondary) {
    if (!server || state != NET_CONNECTED) return;
    MsgLoadout lo = { MSG_LOADOUT, primary, secondary };
    net_send(server, &lo, sizeof lo, 1); tx_acc += (uint32_t)sizeof lo;
}

void net_send_switch_weap(uint8_t weapon, uint16_t switch_seq) {
    if (!server || state != NET_CONNECTED) return;
    MsgSwitchWeap sw = { MSG_SWITCH_WEAP, weapon, switch_seq };
    net_send(server, &sw, sizeof sw, 1); tx_acc += (uint32_t)sizeof sw;
}

void net_send_buy_item(uint8_t item) {
    if (!server || state != NET_CONNECTED) return;
    MsgBuyItem bi = { MSG_BUY_ITEM, item };
    net_send(server, &bi, sizeof bi, 1); tx_acc += (uint32_t)sizeof bi;
}

void net_send_throw_nade(uint8_t nade_type, float yaw, float pitch) {
    if (!server || state != NET_CONNECTED) return;
    MsgThrowNade tn = { MSG_THROW_NADE, nade_type, proto_pack_ang(yaw), proto_pack_ang(pitch) };
    net_send(server, &tn, sizeof tn, 1); tx_acc += (uint32_t)sizeof tn;
}

void net_poll(void) {
    if (!host) return;
    uint32_t now = enet_time_get();
    for (int i = 0; i < DELAY_CAP; i++) {
        if (tx_delay[i].used && (int32_t)(now - tx_delay[i].due_ms) >= 0) {
            if (server && state == NET_CONNECTED) { net_send(server, tx_delay[i].data, tx_delay[i].len, 0); tx_acc += (uint32_t)tx_delay[i].len; }
            tx_delay[i].used = 0;
        }
        if (rx_delay[i].used && (int32_t)(now - rx_delay[i].due_ms) >= 0) { dispatch_rx(rx_delay[i].data, rx_delay[i].len); rx_delay[i].used = 0; }
    }
    ENetEvent ev;
    while (enet_host_service(host, &ev, 0) > 0) {
        if (ev.type == ENET_EVENT_TYPE_CONNECT) {
            MsgHello h = { MSG_HELLO, PROTOCOL_VERSION, {0} };
            memcpy(h.name, my_name, NAME_LEN); net_send(server, &h, sizeof h, 1); tx_acc += (uint32_t)sizeof h;
        } else if (ev.type == ENET_EVENT_TYPE_RECEIVE) {
            rx_acc += (uint32_t)ev.packet->dataLength;
            uint8_t t = ev.packet->dataLength > 0 ? ev.packet->data[0] : 0;
            int unrel = (t == MSG_SNAPSHOT || t == MSG_SHOT || t == MSG_PONG);
            if (!(unrel && sim_drop())) {
                if (unrel && stats.sim_lag_ms > 0) delay_push(rx_delay, ev.packet->data, ev.packet->dataLength, (uint32_t)((stats.sim_lag_ms + 1) / 2));
                else dispatch_rx(ev.packet->data, ev.packet->dataLength);
            }
            enet_packet_destroy(ev.packet);
        } else if (ev.type == ENET_EVENT_TYPE_DISCONNECT) {
            if (state != NET_FAILED) { snprintf(status, sizeof status, state == NET_CONNECTED ? "Disconnected" : "Connect failed"); state = NET_FAILED; }
            server = NULL; player_id = -1;
        }
    }
    if (server && state == NET_CONNECTED && now - ping_ms_last >= 1000) {
        MsgPing p = { MSG_PING, now };
        if (stats.sim_lag_ms > 0) delay_push(tx_delay, &p, sizeof p, (uint32_t)(stats.sim_lag_ms / 2));
        else { net_send(server, &p, sizeof p, 0); tx_acc += (uint32_t)sizeof p; }
        ping_ms_last = now;
    }
    if (now - bw_ms >= 1000) { stats.tx_kbps = (float)tx_acc / 1024.0f; stats.rx_kbps = (float)rx_acc / 1024.0f; tx_acc = rx_acc = 0; bw_ms = now; }
}

void net_shutdown(void) { net_disconnect(); if (host) { enet_host_destroy(host); host = NULL; } enet_deinitialize(); }
NetState net_state(void) { return state; }
int net_player_id(void) { return player_id; }
const char *net_state_text(void) { return status; }
const NetStats *net_stats(void) { return &stats; }
const NetRosterEntry *net_roster(int id) { return (id >= 0 && id < MAX_PLAYERS) ? &roster[id] : NULL; }
int net_take_welcome(MsgWelcome *o)  { if (!has_welcome) return 0; *o = pending_welcome; has_welcome = 0; return 1; }
int net_pop_snapshot(MsgSnapshot *o) { if (!qs_c) return 0; *o = q_snap[qs_h]; qs_h = (qs_h + 1) % Q_SNAP_CAP; qs_c--; return 1; }
int net_pop_shot(MsgShot *o)         { if (!qsh_c) return 0; *o = q_shot[qsh_h]; qsh_h = (qsh_h + 1) % Q_EVT_CAP; qsh_c--; return 1; }
int net_pop_kill(MsgKill *o)         { if (!qk_c) return 0; *o = q_kill[qk_h]; qk_h = (qk_h + 1) % Q_EVT_CAP; qk_c--; return 1; }
int net_pop_match(MsgMatch *o)       { if (!qm_c) return 0; *o = q_match[qm_h]; qm_h = (qm_h + 1) % Q_EVT_CAP; qm_c--; return 1; }
int net_pop_round(MsgRound *o)       { if (!qr_c) return 0; *o = q_round[qr_h]; qr_h = (qr_h + 1) % Q_EVT_CAP; qr_c--; return 1; }
