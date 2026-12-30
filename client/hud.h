// Responsive OpenMCFPS in-game HUD: crosshair, sniper scope, radar, buy timer, slot bar, scoreboard.
#ifndef HUD_H
#define HUD_H

#include "config.h"
#include "game_client.h"

void hud_draw_crosshair(int cx, int cy, const CrosshairCfg *xh, int dyn_gap);
void hud_draw(const ClientWorld *w, const ClientConfig *cfg, int show_debug, int show_scoreboard);

#endif
