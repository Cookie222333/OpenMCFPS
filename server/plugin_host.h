// Internal server plugin host & event dispatcher (OpenMCFPS v9.1).
#ifndef PLUGIN_HOST_H
#define PLUGIN_HOST_H

#include "plugin_api.h"

struct SrvStateTag;

void plugin_bridge_bind(void *srv_state, OmcHostApi *out_api);

int  plugin_host_init(const char *dir, const OmcHostApi *host_api);
void plugin_host_shutdown(void);
int  plugin_host_count(void);

void plugin_fire_tick(uint32_t tick);
void plugin_fire_join(int id, const char *name, int team, int is_bot);
void plugin_fire_leave(int id, const char *name);
void plugin_fire_kill(int attacker_id, int victim_id, int weapon_id, int headshot);
void plugin_fire_round_start(int round_num);
void plugin_fire_round_end(int round_num, int winner_team, int score_t, int score_ct);
void plugin_fire_bomb(int event_type, int player_id, int site);

#endif
