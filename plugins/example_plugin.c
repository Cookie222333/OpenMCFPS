// OpenMCFPS Example Server Plugin - Headshot Bonus (+$300) & Match Event Logger.
//
// Build commands (run from repo root):
//   Windows (MSVC):  cl /LD /O2 /Iserver plugins/example_plugin.c /Fe:plugins/example_plugin.dll
//   Linux (GCC):     gcc -shared -fPIC -O2 -Iserver plugins/example_plugin.c -o plugins/example_plugin.so
//   macOS (Clang):   clang -shared -fPIC -O2 -Iserver plugins/example_plugin.c -o plugins/example_plugin.dylib
//
// Then start the server:
//   ./tinyfps_server --port 27015 --plugins plugins --bots 4
#include <stdio.h>
#include "plugin_api.h"

static const OmcHostApi *g_host = NULL;

static int on_init(const OmcHostApi *host)
{
    g_host = host;
    g_host->log_msg("hs_bonus", "initialized (+$300 bonus on every headshot kill)");
    return 0;
}

static void on_shutdown(void)
{
    if (g_host) g_host->log_msg("hs_bonus", "shutdown");
}

static void on_player_join(int id, const char *name, int team, int is_bot)
{
    if (!g_host || is_bot) return;
    char buf[128];
    snprintf(buf, sizeof buf, "welcome %s (#%d, team=%s)", name, id, team == 0 ? "T" : "CT");
    g_host->log_msg("hs_bonus", buf);
}

static void on_player_kill(int attacker_id, int victim_id, int weapon_id, int headshot)
{
    (void)victim_id; (void)weapon_id;
    if (!g_host || !headshot || attacker_id < 0) return;
    OmcPlayerView pv;
    if (!g_host->get_player_info(attacker_id, &pv)) return;
    g_host->give_money(attacker_id, 300);
    char buf[128];
    snprintf(buf, sizeof buf, "headshot bonus +$300 -> %s (now $%d)", pv.name, pv.money + 300);
    g_host->log_msg("hs_bonus", buf);
}

static void on_round_end(int round_num, int winner_team, int score_t, int score_ct)
{
    if (!g_host) return;
    char buf[128];
    snprintf(buf, sizeof buf, "round %d finished -> %s wins (T %d : %d CT)",
             round_num, winner_team == 0 ? "T" : "CT", score_t, score_ct);
    g_host->log_msg("hs_bonus", buf);
}

static void on_bomb_event(int event_type, int player_id, int site)
{
    if (!g_host) return;
    const char *ev = (event_type == OMC_BOMB_PLANTED) ? "PLANTED"
                   : (event_type == OMC_BOMB_DEFUSED) ? "DEFUSED" : "EXPLODED";
    char buf[128];
    snprintf(buf, sizeof buf, "C4 %s at site %c (player #%d)", ev, site == 0 ? 'A' : 'B', player_id);
    g_host->log_msg("hs_bonus", buf);
}

static const OmcPluginInfo PLUGIN_INFO = {
    OMCFPS_PLUGIN_API_VERSION,
    "hs_bonus",
    "1.0.0",
    "OpenMCFPS",
    on_init,
    on_shutdown,
    NULL,
    on_player_join,
    NULL,
    on_player_kill,
    NULL,
    on_round_end,
    on_bomb_event
};

OMCFPS_EXPORT const OmcPluginInfo *omcfps_plugin_entry(void)
{
    return &PLUGIN_INFO;
}
