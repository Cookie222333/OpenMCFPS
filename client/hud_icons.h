// Crisp minimalist 2D silhouette icons for CS2 weapons & 4 utility grenades (no text labels needed!).
#ifndef HUD_ICONS_H
#define HUD_ICONS_H

#include "raylib.h"

void hud_draw_weapon_icon(int weapon_id, Rectangle r, Color col);
void hud_draw_nade_icon(int nade_type, Rectangle r, Color col);

#endif
