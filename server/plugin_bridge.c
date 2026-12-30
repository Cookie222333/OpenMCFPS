// Bridges SrvState internals to the public C ABI OmcHostApi table for loaded server plugins.
#include "plugin_host.h"

#include <stdio.h>
#include <string.h>
#include "srv_state.h"
#include "weapons.h"

static SrvState *g_srv = NULL;

static void host_log_msg(const char *plugin_name, const char *msg)
{
    printf("[plugin:%s] %s\n", plugin_name ? plugin_name : "?", msg ? msg : "");
}

static uint32_t host_get_tick(void) { return g_srv ? g_srv->tick : 0u; }
static int host_get_game_mode(void) { return g_srv ? g_srv->game_mode : 0; }
static int host_get_round_num(void) { return g_srv ? (int)g_srv->round_num : 0; }

static void host_get_scores(int *score_t, int *score_ct)
{
    if (score_t)  *score_t  = g_srv ? (int)g_srv->score_t  : 0;
    if (score_ct) *score_ct = g_srv ? (int)g_srv->score_ct : 0;
}

static int host_get_player_count(void)
{
    if (!g_srv) return 0;
    int n = 0;
    for (int i = 0; i < MAX_PLAYERS; i++) n += g_srv->players[i].used;
    return n;
}

static int host_get_player_info(int id, OmcPlayerView *out)
{
    if (!g_srv || !out || id < 0 || id >= MAX_PLAYERS || !g_srv->players[id].used) return 0;
    const SrvPlayer *p = &g_srv->players[id];
    memset(out, 0, sizeof *out);
    out->id     = id;
    out->is_bot = p->is_bot;
    out->team   = p->team;
    out->alive  = p->sim.alive;
    out->hp     = p->sim.hp;
    out->armor  = p->armor;
    out->helmet = p->helmet;
    out->money  = p->money;
    out->weapon = p->sim.weapon;
    out->kills  = p->kills;
    out->deaths = p->deaths;
    out->x = p->sim.x; out->y = p->sim.y; out->z = p->sim.z;
    snprintf(out->name, sizeof out->name, "%s", p->name);
    return 1;
}

static void host_give_money(int id, int delta)
{
    if (!g_srv || id < 0 || id >= MAX_PLAYERS || !g_srv->players[id].used) return;
    int m = (int)g_srv->players[id].money + delta;
    if (m < 0) m = 0;
    if (m > MAX_MONEY) m = MAX_MONEY;
    g_srv->players[id].money = (uint16_t)m;
}

static void host_set_hp(int id, int hp)
{
    if (!g_srv || id < 0 || id >= MAX_PLAYERS || !g_srv->players[id].used || !g_srv->players[id].sim.alive) return;
    if (hp < 1) hp = 1;
    if (hp > PLAYER_MAX_HP) hp = PLAYER_MAX_HP;
    g_srv->players[id].sim.hp = (uint8_t)hp;
}

static void host_give_weapon(int id, int weapon_id)
{
    if (!g_srv || id < 0 || id >= MAX_PLAYERS || !g_srv->players[id].used) return;
    if (weapon_id < 0 || weapon_id >= WEAP_COUNT) return;
    SrvPlayer *p = &g_srv->players[id];
    const WeaponDef *w = weapon_def(weapon_id);
    if (weapon_is_primary(weapon_id))   { p->next_primary   = (uint8_t)weapon_id; p->sim.primary_weap   = (uint8_t)weapon_id; }
    if (weapon_is_secondary(weapon_id)) { p->next_secondary = (uint8_t)weapon_id; p->sim.secondary_weap = (uint8_t)weapon_id; }
    p->sim.ammo[weapon_id]    = w->mag_size;
    p->sim.reserve[weapon_id] = w->max_reserve;
    p->sim.weapon = (uint8_t)weapon_id;
}

void plugin_bridge_bind(void *srv_state, OmcHostApi *out_api)
{
    g_srv = (SrvState *)srv_state;
    out_api->api_version      = OMCFPS_PLUGIN_API_VERSION;
    out_api->log_msg          = host_log_msg;
    out_api->get_tick         = host_get_tick;
    out_api->get_game_mode    = host_get_game_mode;
    out_api->get_round_num    = host_get_round_num;
    out_api->get_scores       = host_get_scores;
    out_api->get_player_count = host_get_player_count;
    out_api->get_player_info  = host_get_player_info;
    out_api->give_money       = host_give_money;
    out_api->set_hp           = host_set_hp;
    out_api->give_weapon      = host_give_weapon;
}
