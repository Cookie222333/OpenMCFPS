// Offline practice range weapon, CS spray recoil & local grenade simulation.
#ifndef GC_OFFLINE_H
#define GC_OFFLINE_H

#include "game_client.h"

void gc_spawn_aim_botz(ClientWorld *w);
void gc_step_aim_botz(ClientWorld *w, float dt);
void gc_trigger_gun_shake(ClientWorld *w, int weap);
void gc_step_offline_weapon(ClientWorld *w, const InputCmd *cmd);
void gc_step_offline_nades(ClientWorld *w, float dt);

#endif
