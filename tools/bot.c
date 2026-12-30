// Headless verification bot & offline unit test runner (OpenMCFPS protocol v7).
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "map.h"
#include "netutil.h"
#include "protocol.h"
#include "sim.h"
#include "weapons.h"

static int run_offline_checks(void)
{
    int ok = 1;
    // 1. Verify EVERY map passes 3D layered BFS connectivity!
    for (int i = 0; i < map_count(); i++) {
        Map m; map_load(&m, i);
        char err[128] = { 0 };
        if (!map_verify_connectivity(&m, err, (int)sizeof err)) {
            printf("[verify] FAIL map #%d (%s): %s\n", i, m.code, err);
            ok = 0;
        } else {
            printf("[verify] OK map #%d (%s) %dx%d spawns=%d sites=%d/%d\n",
                   i, m.code, m.w, m.h, m.spawn_count, m.sites[0].valid, m.sites[1].valid);
        }
    }
    // 2. Verify MC-balanced damage curve: AK-47 helmeted HS < 100 (no insta-tap), while AWP chest WITH armor >= 100!
    int ak_hd = weapon_damage_zone(WEAP_AK47, 25.0f, HIT_HEAD);
    int ak_ch = weapon_damage_zone(WEAP_AK47, 25.0f, HIT_CHEST);
    int ak_helm = (int)(ak_hd * 0.78f);
    int awp_armored_chest = (int)(weapon_damage_zone(WEAP_AWP, 50.0f, HIT_CHEST) * 0.74f);
    int awp_helm = (int)(weapon_damage_zone(WEAP_AWP, 50.0f, HIT_HEAD) * 0.78f);
    if (ak_hd <= ak_ch * 2 || ak_helm >= PLAYER_MAX_HP || awp_helm < PLAYER_MAX_HP || awp_armored_chest < PLAYER_MAX_HP) {
        printf("[verify] FAIL balance: AK helm_hs=%d ch=%d | AWP helm_hs=%d armored_ch=%d\n", ak_helm, ak_ch, awp_helm, awp_armored_chest);
        ok = 0;
    } else {
        printf("[verify] OK balance: AK helm_hs=%d chest=%d | AWP helm_hs=%d armored_ch=%d\n", ak_helm, ak_ch, awp_helm, awp_armored_chest);
    }
    // 3. Verify all 34 CS2 firearms have optional ADS optics and better scoped spread than running!
    for (int w = WEAP_GLOCK; w <= WEAP_SCAR20; w++) {
        const WeaponDef *wd = weapon_def(w);
        float sp_ads = weapon_spread_now(w, 0.0f, 1, 0, 1);
        float sp_run = weapon_spread_now(w, 6.8f, 1, 0, 0);
        if (!wd->can_scope || sp_ads >= sp_run) {
            printf("[verify] FAIL optic/spread check on %s (ads=%.4f run=%.4f)\n", wd->code, sp_ads, sp_run);
            ok = 0;
        }
    }
    printf("[verify] %s\n", ok ? "ALL CHECKS PASS" : "FAILED");
    return ok ? 0 : 1;
}

int main(int argc, char **argv)
{
    const char *hostname = "127.0.0.1", *name = "Notch";
    int port = DEFAULT_PORT, duration_ms = 3000, combat = 0, loss_pct = 0;
    int primary = WEAP_AK47, secondary = WEAP_GLOCK;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--verify")) return run_offline_checks();
        if (!strcmp(argv[i], "--host") && i + 1 < argc) hostname = argv[++i];
        else if (!strcmp(argv[i], "--port") && i + 1 < argc) port = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--name") && i + 1 < argc) name = argv[++i];
        else if (!strcmp(argv[i], "--timeout") && i + 1 < argc) duration_ms = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--loss") && i + 1 < argc) loss_pct = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--pri") && i + 1 < argc) primary = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--sec") && i + 1 < argc) secondary = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--combat")) combat = 1;
    }
    setvbuf(stdout, NULL, _IONBF, 0);
    if (enet_initialize() != 0) { puts("[bot] FAIL enet init"); return 1; }
    ENetHost *cl = enet_host_create(NULL, 1, CH_COUNT, 0, 0);
    ENetAddress addr; enet_address_set_host(&addr, hostname); addr.port = (enet_uint16)port;
    ENetPeer *peer = cl ? enet_host_connect(cl, &addr, CH_COUNT, 0) : NULL;
    if (!peer) { puts("[bot] FAIL no peer"); return 1; }

    int my_id = -1, rejected = 0, snaps = 0, shots = 0, kills = 0, moved = 0, got_start = 0;
    int saw_knife = 0, saw_gun_back = 0, mode = 0, bought_armor = 0;
    uint8_t my_sec = WEAP_GLOCK;
    float start_x = 0, start_z = 0, my_x = 0, my_y = 0, my_z = 0, yaw = 0, pitch = 0;
    uint32_t seq = 1, last_tick = 0, rx_bytes = 0, rng = 0x777u;
    uint16_t sw_seq = 1;

    uint32_t t0 = enet_time_get(), next_in = t0;
    while ((int32_t)(enet_time_get() - t0) < duration_ms && !rejected) {
        ENetEvent ev;
        while (enet_host_service(cl, &ev, 10) > 0) {
            if (ev.type == ENET_EVENT_TYPE_CONNECT) {
                MsgHello h = { MSG_HELLO, PROTOCOL_VERSION, {0} };
                snprintf(h.name, NAME_LEN, "%s", name); net_send(peer, &h, sizeof h, 1);
            } else if (ev.type == ENET_EVENT_TYPE_RECEIVE) {
                rx_bytes += (uint32_t)ev.packet->dataLength;
                const uint8_t *d = ev.packet->data;
                if (d[0] == MSG_WELCOME && ev.packet->dataLength >= sizeof(MsgWelcome)) {
                    my_id = d[1]; mode = d[7];
                    next_in = enet_time_get();
                    if (mode == MODE_DEFUSE) {
                        // Pistol round starts at $800 -> buy Kevlar ($650) via MSG_BUY_ITEM!
                        MsgBuyItem bi = { MSG_BUY_ITEM, BUY_KEVLAR };
                        net_send(peer, &bi, sizeof bi, 1);
                    } else {
                        MsgLoadout lo = { MSG_LOADOUT, (uint8_t)primary, (uint8_t)secondary };
                        net_send(peer, &lo, sizeof lo, 1);
                    }
                    printf("[bot] welcome id=%d map=%d mode=%d\n", my_id, d[3], mode);
                } else if (d[0] == MSG_REJECT) rejected = 1;
                else if (d[0] == MSG_SNAPSHOT && ev.packet->dataLength >= offsetof(MsgSnapshot, players)) {
                    MsgSnapshot sn; memset(&sn, 0, sizeof sn);
                    memcpy(&sn, d, ev.packet->dataLength < sizeof sn ? ev.packet->dataLength : sizeof sn);
                    snaps++; last_tick = sn.tick;
                    if (sn.local_armor >= 100) bought_armor = 1;
                    if (sn.local_sec < WEAP_COUNT) my_sec = sn.local_sec;
                    float best_d = 1e9f; int ti = -1;
                    uint8_t target_gun = (mode == MODE_DEFUSE) ? my_sec : (uint8_t)primary;
                    for (int i = 0; i < sn.player_count && i < MAX_PLAYERS; i++) {
                        const SnapPlayer *sp = &sn.players[i];
                        float px = proto_unpack_pos(sp->x), py = proto_unpack_pos(sp->y), pz = proto_unpack_pos(sp->z);
                        if ((int)sp->id == my_id) {
                            my_x = px; my_y = py; my_z = pz;
                            if (sp->weapon == WEAP_KNIFE) saw_knife = 1;
                            if (saw_knife && sp->weapon == target_gun) saw_gun_back = 1;
                            if (!got_start) { start_x = px; start_z = pz; got_start = 1; }
                            else if (fabsf(px - start_x) + fabsf(pz - start_z) > 0.25f) moved = 1;
                        } else if (sp->flags & PFLAG_ALIVE) {
                            float dx = px - my_x, dz = pz - my_z, d2 = dx * dx + dz * dz;
                            if (d2 < best_d) { best_d = d2; ti = i; }
                        }
                    }
                    if (combat && ti >= 0) {
                        const SnapPlayer *t = &sn.players[ti];
                        float dx = proto_unpack_pos(t->x) - my_x, dy = (proto_unpack_pos(t->y) + 1.2f) - (my_y + 1.58f), dz = proto_unpack_pos(t->z) - my_z;
                        yaw = atan2f(dx, dz); pitch = atan2f(dy, sqrtf(dx*dx + dz*dz) + 0.01f);
                    }
                } else if (d[0] == MSG_SHOT) shots++;
                else if (d[0] == MSG_KILL) kills++;
                enet_packet_destroy(ev.packet);
            } else if (ev.type == ENET_EVENT_TYPE_DISCONNECT) rejected = 2;
        }
        uint32_t now = enet_time_get();
        if (my_id >= 0 && (int32_t)(now - next_in) >= 0) {
            next_in += 33; rng = rng * 1664525u + 1013904223u;
            // Test reliable QQ quick-switch via MSG_SWITCH_WEAP!
            if (seq == 12) {
                MsgSwitchWeap sw = { MSG_SWITCH_WEAP, WEAP_KNIFE, ++sw_seq };
                net_send(peer, &sw, sizeof sw, 1);
            } else if (seq == 28) {
                MsgSwitchWeap sw = { MSG_SWITCH_WEAP, (uint8_t)(mode == MODE_DEFUSE ? my_sec : primary), ++sw_seq };
                net_send(peer, &sw, sizeof sw, 1);
            }
            if (loss_pct == 0 || (int)((rng >> 16) % 100u) >= loss_pct) {
                uint16_t btns = BTN_FWD;
                if (combat && seq > 28 && (seq % 2 == 0)) btns |= BTN_FIRE;
                MsgInput mi = { MSG_INPUT, seq, last_tick, btns, 255, proto_pack_ang(yaw), proto_pack_ang(pitch), 33 };
                net_send(peer, &mi, sizeof mi, 0);
            }
            seq++;
        }
    }

    enet_peer_disconnect(peer, 0);
    ENetEvent ev; while (enet_host_service(cl, &ev, 150) > 0) if (ev.type == ENET_EVENT_TYPE_RECEIVE) enet_packet_destroy(ev.packet);
    enet_host_destroy(cl); enet_deinitialize();

    float rx_kbps = ((float)rx_bytes / 1024.0f) / ((float)duration_ms / 1000.0f);
    printf("[bot] snaps=%d moved=%d qq=%d/%d armor=%d shots=%d kills=%d rx=%.2f KB/s\n",
           snaps, moved, saw_knife, saw_gun_back, bought_armor, shots, kills, rx_kbps);
    int ok = (my_id >= 0 && !rejected && snaps >= 10 && saw_knife && saw_gun_back && rx_kbps <= 30.0f);
    puts(ok ? "[bot] PASS" : "[bot] FAIL");
    return ok ? 0 : 1;
}
