#include "game_server.h"

#include <stdio.h>
#include <string.h>
#include "bot_ai.h"
#include "combat.h"
#include "economy.h"
#include "nades.h"
#include "plugin_host.h"
#include "srv_net.h"
#include "srv_state.h"

static SrvState   g;
static OmcHostApi g_plugin_api;
static const char *BOT_NAMES[] = {
    "Notch", "Alex", "Steve", "jeb_", "Dinnerbone", "Herobrine", "Grumm", "Etho", "Sparklez", "Mumbo"
};
static const uint8_t BOT_PRI[6] = { WEAP_AK47, WEAP_M4A1S, WEAP_MP9, WEAP_FAMAS, WEAP_AWP, WEAP_XM1014 };

static int pick_bomb_carrier(void)
{
    // Prioritize human Terrorists (rotating across rounds) so players always experience carrying C4!
    int humans[MAX_PLAYERS], hn = 0, bots[MAX_PLAYERS], bn = 0;
    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (!g.players[i].used || g.players[i].team != TEAM_T) continue;
        if (!g.players[i].is_bot) humans[hn++] = i;
        else bots[bn++] = i;
    }
    if (hn > 0) return humans[g.round_num % (uint8_t)hn];
    if (bn > 0) return bots[g.round_num % (uint8_t)bn];
    return -1;
}

static void start_round(void)
{
    g.round_num++;
    g.round_phase = (g.game_mode == MODE_DEFUSE) ? RPHASE_FREEZE : RPHASE_LIVE;
    g.match_timer = (g.game_mode == MODE_DEFUSE) ? FREEZE_TIME : (float)g.time_limit;
    g.buy_timer   = (g.game_mode == MODE_DEFUSE) ? BUY_WINDOW_TIME : 0.0f;
    g.bomb_state = BOMB_NONE; g.bomb_carrier = -1; g.bomb_timer = 0.0f; g.action_prog = 0;
    g.bomb_planted_this_round = 0;
    nades_reset(&g);
    bot_ai_reset();

    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (!g.players[i].used) continue;
        g.players[i].q_count = 0;
        combat_spawn_player(&g, i);
        econ_bot_auto_buy(&g, i);
    }
    if (g.game_mode == MODE_DEFUSE) {
        int carrier = pick_bomb_carrier();
        if (carrier >= 0) { g.bomb_state = BOMB_CARRIED; g.bomb_carrier = (int8_t)carrier; }
    }
    MsgRound mr = { MSG_ROUND, 0, 255, 0, g.round_num };
    srv_broadcast(&g, &mr, sizeof mr, 1);
    plugin_fire_round_start(g.round_num);
    printf("[server] round %d started (mode=%d, T=%d CT=%d, carrier=%d)\n",
           g.round_num, g.game_mode, g.score_t, g.score_ct, g.bomb_carrier);
}

static void start_match(int map_idx)
{
    g.map_index = map_idx % map_count();
    map_load(&g.map, g.map_index);
    memset(g.pickups, 0, sizeof g.pickups);
    lag_comp_reset(&g.lag);
    g.match_state = MATCH_PLAYING;
    g.round_num = 0; g.halftime_done = 0; g.score_t = g.score_ct = 0; g.winner_id = 255;
    for (int i = 0; i < MAX_PLAYERS; i++) { g.players[i].kills = 0; g.players[i].deaths = 0; }
    econ_reset_half(&g);
    MsgMatch m = { MSG_MATCH, MATCH_PLAYING, 255, (uint8_t)g.map_index, (uint8_t)g.game_mode };
    srv_broadcast(&g, &m, sizeof m, 1);
    start_round();
}

static void spawn_bots(void)
{
    int target = g.bot_count;
    if (target > MAX_PLAYERS - 1) target = MAX_PLAYERS - 1;
    int cur = 0;
    for (int i = 0; i < MAX_PLAYERS; i++) if (g.players[i].used && g.players[i].is_bot) cur++;
    for (int i = MAX_PLAYERS - 1; i >= 0 && cur < target; i--) {
        if (g.players[i].used) continue;
        SrvPlayer *p = &g.players[i]; memset(p, 0, sizeof *p);
        p->used = 1; p->is_bot = 1; p->team = (uint8_t)(cur & 1);
        p->next_primary = BOT_PRI[cur % 6]; p->next_secondary = (uint8_t)(1 + (cur % 3));
        econ_init_player(&g, i);
        snprintf(p->name, NAME_LEN, "%s", BOT_NAMES[cur % 10]);
        combat_spawn_player(&g, i);
        econ_bot_auto_buy(&g, i);
        srv_net_broadcast_player(&g, i, 1);
        cur++;
    }
    if (g.game_mode == MODE_DEFUSE && g.bomb_state == BOMB_NONE) {
        int carrier = pick_bomb_carrier();
        if (carrier >= 0) { g.bomb_state = BOMB_CARRIED; g.bomb_carrier = (int8_t)carrier; }
    }
}

int srv_init(const SrvConfig *cfg)
{
    memset(&g, 0, sizeof g);
    g.owns_enet = cfg->init_enet;
    g.map_index = cfg->map_index >= 0 ? cfg->map_index : 0;
    g.bot_count = cfg->bot_count > 0 ? cfg->bot_count : 0;
    g.game_mode = cfg->game_mode;
    g.limit = cfg->limit > 0 ? cfg->limit : (g.game_mode == MODE_DEFUSE ? DEFAULT_ROUND_LIM : DEFAULT_FRAG_LIM);
    g.time_limit = cfg->time_limit > 0 ? cfg->time_limit : DEFAULT_TIME_LIM;

    if (g.owns_enet && enet_initialize() != 0) { fprintf(stderr, "[server] enet init failed\n"); return 1; }
    ENetAddress addr = { ENET_HOST_ANY, (enet_uint16)(cfg->port > 0 ? cfg->port : DEFAULT_PORT) };
    if (cfg->bind_addr && cfg->bind_addr[0] && enet_address_set_host(&addr, cfg->bind_addr) != 0) return 1;
    g.host = enet_host_create(&addr, MAX_PLAYERS, CH_COUNT, 0, 0);
    if (!g.host) { fprintf(stderr, "[server] cannot bind UDP %d\n", addr.port); return 1; }
    g.tx_last_ms = enet_time_get();
    plugin_bridge_bind(&g, &g_plugin_api);
    if (cfg->plugin_dir && cfg->plugin_dir[0]) plugin_host_init(cfg->plugin_dir, &g_plugin_api);
    start_match(g.map_index);
    spawn_bots();
    printf("[server] listening UDP %d, %d Hz, map='%s', mode=%d, bots=%d, plugins=%d\n",
           addr.port, TICK_RATE, g.map.code, g.game_mode, g.bot_count, plugin_host_count());
    return 0;
}

void srv_poll(int wait_ms)
{
    ENetEvent ev; if (!g.host) return;
    if (wait_ms > 0 && enet_host_service(g.host, &ev, (enet_uint32)wait_ms) > 0) srv_net_handle_event(&g, &ev);
    while (enet_host_service(g.host, &ev, 0) > 0) srv_net_handle_event(&g, &ev);
}

static void end_round(uint8_t win_team, uint8_t evt)
{
    if (win_team == TEAM_T) g.score_t++; else g.score_ct++;
    g.round_phase = RPHASE_END; g.match_timer = ROUND_END_TIME; g.buy_timer = 0.0f;
    econ_on_round_end(&g, win_team, evt);
    MsgRound mr = { MSG_ROUND, evt, win_team, g.bomb_site, g.round_num };
    srv_broadcast(&g, &mr, sizeof mr, 1);
    plugin_fire_round_end(g.round_num, win_team, g.score_t, g.score_ct);
    printf("[server] round %d ended -> winner=%s (T=%d CT=%d)\n",
           g.round_num, win_team == TEAM_T ? "T" : "CT", g.score_t, g.score_ct);

    if (g.score_t >= g.limit || g.score_ct >= g.limit) {
        g.match_state = MATCH_INTERMISSION; g.match_timer = INTERMISSION_TIME;
        g.winner_id = g.score_t > g.score_ct ? TEAM_T : TEAM_CT;
        MsgMatch m = { MSG_MATCH, MATCH_INTERMISSION, g.winner_id, (uint8_t)g.map_index, (uint8_t)g.game_mode };
        srv_broadcast(&g, &m, sizeof m, 1);
    }
}

static void step_defuse_logic(void)
{
    if (g.buy_timer > 0.0f && (g.buy_timer -= TICK_DT) < 0.0f) g.buy_timer = 0.0f;
    if (g.round_phase == RPHASE_FREEZE) {
        if (g.match_timer <= 0.0f) {
            g.round_phase = RPHASE_LIVE; g.match_timer = ROUND_TIME;
            MsgRound mr = { MSG_ROUND, 1, 255, 0, g.round_num };
            srv_broadcast(&g, &mr, sizeof mr, 1);
        }
        return;
    }
    if (g.round_phase == RPHASE_END) {
        if (g.match_timer <= 0.0f) {
            if (!g.halftime_done && (g.score_t + g.score_ct) >= g.limit - 1) {
                g.halftime_done = 1;
                uint8_t tmp = g.score_t; g.score_t = g.score_ct; g.score_ct = tmp;
                for (int i = 0; i < MAX_PLAYERS; i++)
                    if (g.players[i].used) { g.players[i].team ^= 1; srv_net_broadcast_player(&g, i, 1); }
                econ_reset_half(&g);
                MsgRound mr = { MSG_ROUND, 6, 255, 0, g.round_num };
                srv_broadcast(&g, &mr, sizeof mr, 1);
            }
            start_round();
        }
        return;
    }

    if (g.bomb_state == BOMB_DEFUSED) { end_round(TEAM_CT, 3); return; }
    if (g.bomb_state == BOMB_PLANTED) {
        g.bomb_timer -= TICK_DT;
        if (g.bomb_timer <= 0.0f) { g.bomb_state = BOMB_EXPLODED; plugin_fire_bomb(OMC_BOMB_EXPLODED, -1, g.bomb_site); end_round(TEAM_T, 4); return; }
    } else if (g.match_timer <= 0.0f) { end_round(TEAM_CT, 5); return; }

    int alive_t = 0, alive_ct = 0, total_t = 0, total_ct = 0;
    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (!g.players[i].used) continue;
        if (g.players[i].team == TEAM_T) { total_t++; alive_t += g.players[i].sim.alive; }
        else { total_ct++; alive_ct += g.players[i].sim.alive; }
    }
    if (total_t > 0 && total_ct > 0) {
        if (alive_ct == 0) end_round(TEAM_T, 5);
        else if (alive_t == 0 && g.bomb_state != BOMB_PLANTED) end_round(TEAM_CT, 5);
    }
}

static void step_human(int id)
{
    SrvPlayer *p = &g.players[id];
    int steps = 0;
    while (p->q_count > 0 && steps < 4) {
        InputCmd cmd = p->queue[p->q_head];
        p->q_head = (p->q_head + 1) % INPUT_QUEUE_LEN; p->q_count--;
        if (g.round_phase != RPHASE_FREEZE) {
            sim_step_move(&p->sim, &cmd, &g.map);
            combat_step_bomb(&g, id, &cmd);
        }
        combat_step_weapons(&g, id, &cmd);
        p->last_seq = cmd.seq; p->last_cmd = cmd; steps++;
    }
    if (steps == 0) {
        InputCmd idle = { p->last_seq, g.tick, 0, 255, p->sim.yaw, p->sim.pitch, TICK_DT };
        if (g.round_phase != RPHASE_FREEZE) sim_step_move(&p->sim, &idle, &g.map);
        combat_step_weapons(&g, id, &idle);
    }
}

void srv_tick(void)
{
    g.tick++; g.match_timer -= TICK_DT; g.action_prog = 0;
    if (g.match_state == MATCH_INTERMISSION) {
        if (g.match_timer <= 0.0f) start_match(g.map_index);
        srv_net_send_snapshots(&g); return;
    }

    for (int i = 0; i < MAX_PLAYERS; i++) {
        SrvPlayer *p = &g.players[i]; if (!p->used) continue;
        if (p->hurt_timer > 0.0f) p->hurt_timer -= TICK_DT;
        if (p->drop_cd > 0.0f && (p->drop_cd -= TICK_DT) < 0.0f) p->drop_cd = 0.0f;
        if (!p->sim.alive) {
            if (g.game_mode != MODE_DEFUSE && (p->respawn_cd -= TICK_DT) <= 0.0f) combat_spawn_player(&g, i);
            p->q_count = 0; continue;
        }
        if (p->is_bot) {
            InputCmd cmd; bot_ai_think(&g, i, &cmd);
            if (g.round_phase != RPHASE_FREEZE) { sim_step_move(&p->sim, &cmd, &g.map); combat_step_bomb(&g, i, &cmd); }
            combat_step_weapons(&g, i, &cmd);
        } else step_human(i);
    }

    combat_step_pickups(&g);
    nades_tick(&g);
    plugin_fire_tick(g.tick);
    if (g.game_mode == MODE_DEFUSE) step_defuse_logic();
    else if (g.match_timer <= 0.0f) { g.match_state = MATCH_INTERMISSION; g.match_timer = INTERMISSION_TIME; }

    LagSlot slots[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; i++) {
        slots[i].alive = (uint8_t)(g.players[i].used && g.players[i].sim.alive);
        slots[i].x = g.players[i].sim.x; slots[i].y = g.players[i].sim.y; slots[i].z = g.players[i].sim.z;
    }
    lag_comp_record(&g.lag, g.tick, slots);
    srv_net_send_snapshots(&g);

    uint32_t now = enet_time_get();
    if (now - g.tx_last_ms >= 1000) { g.tx_kbps = (float)g.tx_bytes_sec / 1024.0f; g.tx_bytes_sec = 0; g.tx_last_ms = now; }
}

void srv_shutdown(void) { plugin_host_shutdown(); if (g.host) { enet_host_flush(g.host); enet_host_destroy(g.host); g.host = NULL; } if (g.owns_enet) enet_deinitialize(); }
float srv_tx_kbps(void) { return g.tx_kbps; }
int srv_player_count(void) { int n = 0; for (int i = 0; i < MAX_PLAYERS; i++) n += g.players[i].used; return n; }
