// High-magnification sniper scope & live tactical radar minimap (3D rail reflex is rendered on the gun).
#ifndef HUD_OPTICS_H
#define HUD_OPTICS_H

#include "game_client.h"

void hud_draw_sniper_scope(int sw, int sh, int stage, float sway_x, float sway_y);
void hud_draw_radar(const ClientWorld *w, int x, int y, int size);

#endif
