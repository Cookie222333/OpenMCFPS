// Authentic CS2 economy ($800 start, kill rewards, loss bonus progression, armor/helmet & utility shop).
#ifndef ECONOMY_H
#define ECONOMY_H

#include "srv_state.h"

void econ_reset_half(SrvState *s);
void econ_init_player(SrvState *s, int id);
void econ_on_kill(SrvState *s, int attacker, int weapon);
void econ_on_plant(SrvState *s, int planter);
void econ_on_round_end(SrvState *s, uint8_t win_team, uint8_t evt);
void econ_buy_item(SrvState *s, int id, uint8_t item);
void econ_bot_auto_buy(SrvState *s, int id);

#endif
