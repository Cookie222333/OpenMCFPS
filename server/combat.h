// Server authoritative combat, 4-zone hitscan, knife melee, bomb plant/defuse.
#ifndef COMBAT_H
#define COMBAT_H

#include "srv_state.h"

void combat_spawn_player(SrvState *s, int id);
void combat_step_weapons(SrvState *s, int id, const InputCmd *in);
void combat_step_pickups(SrvState *s);
void combat_step_bomb(SrvState *s, int id, const InputCmd *in);
void combat_drop_bomb(SrvState *s, int id);

#endif
