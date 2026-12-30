#include "srv_net.h"

#include <stdio.h>
#include <string.h>
#include "combat.h"
#include "economy.h"
#include "game_server.h"
#include "nades.h"
#include "plugin_host.h"

void srv_send_to(SrvState *s, ENetPeer *peer, const void *data, size_t len, int reliable)
{
    if (!peer) return;
    net_send(peer, data, len, reliable);
    s->tx_bytes_sec += (uint32_t)len;
}

void srv_broadcast(SrvState *s, const void *data, size_t len, int reliable)
{
    for (int i = 0; i < MAX_PLAYERS; i++)
        if (s->players[i].used && !s->players[i].is_bot && s->players[i].peer)
            srv_send_to(s, s->players[i].peer, data, len, reliable);
}

void srv_net_broadcast_player(SrvState *s, int id, uint8_t active)
{
    MsgPlayerInfo pi = {
        MSG_PLAYER_INFO, (uint8_t)id, active,
        (uint8_t)s->players[id].is_bot, s->players[id].team, {0}
    };
    memcpy(pi.name, s->players[id].name, NAME_LEN);
    srv_broadcast(s, &pi, sizeof pi, 1);
}

static uint8_t pick_balanced_team(const SrvState *s)
{
    int c0 = 0, c1 = 0;
    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (!s->players[i].used) continue;
        if (s->players[i].team == TEAM_T) c0++; else c1++;
    }
    return c0 <= c1 ? TEAM_T : TEAM_CT;
}

static void reject_peer(SrvState *s, ENetPeer *peer, uint8_t reason)
{
    MsgReject r = { MSG_REJECT, reason };
    srv_send_to(s, peer, &r, sizeof r, 1);
    enet_peer_disconnect_later(peer, 0);
}

static void on_hello(SrvState *s, ENetPeer *peer, const uint8_t *data, size_t len)
{
    MsgHello h;
    if (len < sizeof h || peer->data) return;
    memcpy(&h, data, sizeof h);
    if (h.version != PROTOCOL_VERSION) { reject_peer(s, peer, REJECT_VERSION); return; }

    int id = -1;
    for (int i = 0; i < MAX_PLAYERS && id < 0; i++) if (!s->players[i].used) id = i;
    if (id < 0) {
        for (int i = MAX_PLAYERS - 1; i >= 0 && id < 0; i--) {
            if (s->players[i].used && s->players[i].is_bot) {
                combat_drop_bomb(s, i);
                srv_net_broadcast_player(s, i, 0);
                memset(&s->players[i], 0, sizeof s->players[i]);
                id = i;
            }
        }
    }
    if (id < 0) { reject_peer(s, peer, REJECT_FULL); return; }

    SrvPlayer *p = &s->players[id];
    memset(p, 0, sizeof *p);
    p->used = 1; p->peer = peer;
    p->team = pick_balanced_team(s);
    econ_init_player(s, id);
    p->last_rx_ms = enet_time_get();
    memcpy(p->name, h.name, NAME_LEN); p->name[NAME_LEN - 1] = '\0';
    if (!p->name[0]) snprintf(p->name, NAME_LEN, "Steve%d", id);
    peer->data = (void *)(intptr_t)(id + 1);
    enet_peer_timeout(peer, 16, 4000, 8000);
    combat_spawn_player(s, id);

    // Give C4 to joining human Terrorist if bomb is uncarried or held by a bot during buy/freeze window!
    if (s->game_mode == MODE_DEFUSE && p->team == TEAM_T) {
        int bot_holding = (s->bomb_state == BOMB_CARRIED && s->bomb_carrier >= 0 &&
                           s->players[s->bomb_carrier].is_bot && s->buy_timer > 0.0f);
        if (s->bomb_state == BOMB_NONE || bot_holding) {
            s->bomb_state = BOMB_CARRIED;
            s->bomb_carrier = (int8_t)id;
        }
    }

    MsgWelcome w = { MSG_WELCOME, (uint8_t)id, TICK_RATE, (uint8_t)s->map_index,
                     (uint8_t)s->limit, (uint16_t)s->time_limit, (uint8_t)s->game_mode };
    srv_send_to(s, peer, &w, sizeof w, 1);

    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (!s->players[i].used || i == id) continue;
        MsgPlayerInfo pi = {
            MSG_PLAYER_INFO, (uint8_t)i, 1,
            (uint8_t)s->players[i].is_bot, s->players[i].team, {0}
        };
        memcpy(pi.name, s->players[i].name, NAME_LEN);
        srv_send_to(s, peer, &pi, sizeof pi, 1);
    }
    srv_net_broadcast_player(s, id, 1);
    plugin_fire_join(id, p->name, p->team, p->is_bot);
    printf("[server] '%s' joined #%d (team=%d, %d online)\n", p->name, id, p->team, srv_player_count());
}

static void on_input(SrvState *s, ENetPeer *peer, const uint8_t *data, size_t len)
{
    int id = (int)(intptr_t)peer->data - 1;
    MsgInput mi;
    if (id < 0 || id >= MAX_PLAYERS || !s->players[id].used || len < sizeof mi) return;
    memcpy(&mi, data, sizeof mi);
    SrvPlayer *p = &s->players[id];
    p->last_rx_ms = enet_time_get();
    if (mi.seq <= p->last_seq) return;
    InputCmd cmd = { mi.seq, mi.render_tick, mi.buttons, mi.want_weapon,
                     proto_unpack_ang(mi.yaw), proto_unpack_ang(mi.pitch), TICK_DT };
    if (p->q_count < INPUT_QUEUE_LEN) p->queue[(p->q_head + p->q_count++) % INPUT_QUEUE_LEN] = cmd;
    else { p->queue[p->q_head] = cmd; p->q_head = (p->q_head + 1) % INPUT_QUEUE_LEN; }
}

static void on_switch_weap(SrvState *s, ENetPeer *peer, const uint8_t *data, size_t len)
{
    int id = (int)(intptr_t)peer->data - 1;
    MsgSwitchWeap sw;
    if (id < 0 || id >= MAX_PLAYERS || !s->players[id].used || len < sizeof sw) return;
    memcpy(&sw, data, sizeof sw);
    SrvPlayer *p = &s->players[id];
    if (sw.switch_seq == p->last_sw_seq) return;
    p->last_sw_seq = sw.switch_seq;
    combat_switch_weapon(s, id, sw.weapon);
}

static void on_loadout(SrvState *s, ENetPeer *peer, const uint8_t *data, size_t len)
{
    int id = (int)(intptr_t)peer->data - 1;
    MsgLoadout lo;
    if (id < 0 || id >= MAX_PLAYERS || !s->players[id].used || len < sizeof lo) return;
    memcpy(&lo, data, sizeof lo);
    // In Defusal mode, weapons MUST be bought via MSG_BUY_ITEM with $ money (no free guns on join!).
    if (s->game_mode == MODE_DEFUSE) return;
    SrvPlayer *p = &s->players[id];
    if (weapon_is_primary(lo.primary)) { p->next_primary = lo.primary; p->sim.primary_weap = lo.primary; }
    if (weapon_is_secondary(lo.secondary)) { p->next_secondary = lo.secondary; p->sim.secondary_weap = lo.secondary; }
}

static void on_buy_item(SrvState *s, ENetPeer *peer, const uint8_t *data, size_t len)
{
    int id = (int)(intptr_t)peer->data - 1;
    MsgBuyItem bi;
    if (id < 0 || id >= MAX_PLAYERS || !s->players[id].used || len < sizeof bi) return;
    memcpy(&bi, data, sizeof bi);
    econ_buy_item(s, id, bi.item);
}

static void on_throw_nade(SrvState *s, ENetPeer *peer, const uint8_t *data, size_t len)
{
    int id = (int)(intptr_t)peer->data - 1;
    MsgThrowNade tn;
    if (id < 0 || id >= MAX_PLAYERS || !s->players[id].used || len < sizeof tn) return;
    memcpy(&tn, data, sizeof tn);
    nades_throw(s, id, tn.nade_type, proto_unpack_ang(tn.yaw), proto_unpack_ang(tn.pitch));
}

void srv_net_handle_event(SrvState *s, ENetEvent *ev)
{
    switch (ev->type) {
    case ENET_EVENT_TYPE_CONNECT: ev->peer->data = NULL; break;
    case ENET_EVENT_TYPE_RECEIVE:
        if (ev->packet->dataLength > 0) {
            uint8_t t = ev->packet->data[0];
            if (t == MSG_HELLO) on_hello(s, ev->peer, ev->packet->data, ev->packet->dataLength);
            else if (t == MSG_INPUT) on_input(s, ev->peer, ev->packet->data, ev->packet->dataLength);
            else if (t == MSG_SWITCH_WEAP) on_switch_weap(s, ev->peer, ev->packet->data, ev->packet->dataLength);
            else if (t == MSG_LOADOUT) on_loadout(s, ev->peer, ev->packet->data, ev->packet->dataLength);
            else if (t == MSG_BUY_ITEM) on_buy_item(s, ev->peer, ev->packet->data, ev->packet->dataLength);
            else if (t == MSG_THROW_NADE) on_throw_nade(s, ev->peer, ev->packet->data, ev->packet->dataLength);
            else if (t == MSG_PING && ev->packet->dataLength >= sizeof(MsgPing)) {
                MsgPing pong; memcpy(&pong, ev->packet->data, sizeof pong); pong.type = MSG_PONG;
                srv_send_to(s, ev->peer, &pong, sizeof pong, 0);
            }
        }
        enet_packet_destroy(ev->packet);
        break;
    case ENET_EVENT_TYPE_DISCONNECT: {
        int id = (int)(intptr_t)ev->peer->data - 1;
        if (id >= 0 && id < MAX_PLAYERS && s->players[id].used) {
            combat_drop_bomb(s, id);
            plugin_fire_leave(id, s->players[id].name);
            printf("[server] player #%d left\n", id);
            srv_net_broadcast_player(s, id, 0);
            memset(&s->players[id], 0, sizeof s->players[id]);
        }
        ev->peer->data = NULL;
        break;
    }
    default: break;
    }
}

void srv_net_send_snapshots(SrvState *s)
{
    MsgSnapshot snap; memset(&snap, 0, sizeof snap);
    snap.type = MSG_SNAPSHOT; snap.tick = s->tick;
    snap.time_left_ds = (uint16_t)(s->match_timer > 0.0f ? s->match_timer * 10.0f : 0.0f);
    snap.match_state = (uint8_t)s->match_state; snap.game_mode = (uint8_t)s->game_mode;
    snap.round_phase = (uint8_t)s->round_phase; snap.round_num = s->round_num;
    snap.score_t = s->score_t; snap.score_ct = s->score_ct;
    snap.bomb_state = s->bomb_state; snap.bomb_carrier = s->bomb_carrier; snap.bomb_site = s->bomb_site;
    snap.bomb_x = proto_pack_pos(s->bomb_x); snap.bomb_y = proto_pack_pos(s->bomb_y); snap.bomb_z = proto_pack_pos(s->bomb_z);
    snap.bomb_timer_ds = (uint16_t)(s->bomb_timer > 0.0f ? s->bomb_timer * 10.0f : 0.0f);
    snap.action_prog = s->action_prog;
    snap.buy_time_ds = (uint16_t)(s->buy_timer > 0.0f ? s->buy_timer * 10.0f : 0.0f);
    for (int i = 0; i < s->map.pickup_count && i < MAX_PICKUPS; i++)
        if (s->pickups[i].respawn_cd <= 0.0f) snap.pickup_mask |= (uint16_t)(1u << i);

    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (!s->players[i].used) continue;
        const SrvPlayer *p = &s->players[i];
        SnapPlayer *sp = &snap.players[snap.player_count++];
        sp->id = (uint8_t)i; sp->team = p->team;
        sp->flags = (p->sim.alive ? PFLAG_ALIVE : 0) | (p->sim.on_ground ? PFLAG_GROUND : 0) |
                    (p->sim.crouched ? PFLAG_CROUCH : 0) | (p->sim.reload_cd > 0.0f ? PFLAG_RELOAD : 0) |
                    (p->is_bot ? PFLAG_BOT : 0) | (p->hurt_timer > 0.0f ? PFLAG_HURT : 0) |
                    (p->sim.scoped ? PFLAG_SCOPED : 0) |
                    ((s->bomb_state == BOMB_CARRIED && s->bomb_carrier == i) ? PFLAG_HAS_BOMB : 0);
        sp->hp = p->sim.hp; sp->weapon = p->sim.weapon;
        sp->ammo = p->sim.ammo[p->sim.weapon]; sp->reserve = p->sim.reserve[p->sim.weapon];
        sp->kills = p->kills; sp->deaths = p->deaths;
        sp->x = proto_pack_pos(p->sim.x); sp->y = proto_pack_pos(p->sim.y); sp->z = proto_pack_pos(p->sim.z);
        sp->vx = proto_pack_pos(p->sim.vx); sp->vy = proto_pack_pos(p->sim.vy); sp->vz = proto_pack_pos(p->sim.vz);
        sp->yaw = proto_pack_ang(p->sim.yaw); sp->pitch = proto_pack_ang(p->sim.pitch);
    }

    for (int i = 0; i < MAX_NADES && snap.nade_count < MAX_NADES; i++) {
        if (!s->nades[i].active) continue;
        SnapNade *sn = &snap.nades[snap.nade_count++];
        sn->type = s->nades[i].type; sn->state = s->nades[i].state;
        sn->x = proto_pack_pos(s->nades[i].x); sn->y = proto_pack_pos(s->nades[i].y); sn->z = proto_pack_pos(s->nades[i].z);
        sn->timer_ds = (uint8_t)(s->nades[i].timer > 0.0f ? (s->nades[i].timer * 10.0f > 255.0f ? 255.0f : s->nades[i].timer * 10.0f) : 0.0f);
    }

    size_t pack_len = offsetof(MsgSnapshot, players) + (size_t)snap.player_count * sizeof(SnapPlayer);
    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (!s->players[i].used || s->players[i].is_bot || !s->players[i].peer) continue;
        const SrvPlayer *p = &s->players[i];
        snap.last_input_seq = p->last_seq;
        snap.local_money = p->money;
        snap.local_armor = p->armor;
        snap.local_helmet = p->helmet;
        snap.local_pri = p->sim.primary_weap;
        snap.local_sec = p->sim.secondary_weap;
        snap.local_he = p->nades[0]; snap.local_flash = p->nades[1];
        snap.local_smoke = p->nades[2]; snap.local_molotov = p->nades[3];
        int fb = (int)(p->flash_t * 95.0f);
        snap.local_flash_blind = (uint8_t)(fb > 255 ? 255 : (fb < 0 ? 0 : fb));
        int pd = (int)(p->spawn_prot_t * 10.0f);
        snap.local_prot_ds = (uint8_t)(pd > 255 ? 255 : (pd < 0 ? 0 : pd));
        snap.in_buy_zone = (uint8_t)map_in_buy_zone(&s->map, p->team, p->sim.x, p->sim.z);
        snap.last_sw_seq = p->last_sw_seq;
        snap.local_hit_seq = p->hit_seq;
        snap.local_hit_zone = p->hit_is_head;
        snap.local_hit_yaw = proto_pack_ang(p->hit_yaw);
        srv_send_to(s, p->peer, &snap, pack_len, 0);
    }
}
