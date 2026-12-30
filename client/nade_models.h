// Detailed 3D voxel grenade models (HE / Flash / Smoke / Molotov) for 1P held & world flight views.
#ifndef NADE_MODELS_H
#define NADE_MODELS_H

#include "raylib.h"
#include "mc_skin.h"

void nade_draw_world(int type, Vector3 pos, float scale, float time_sec);
void nade_draw_viewmodel(int type, float walk_bob, float equip_t, float inspect_t,
                         float strafe_lean, const McSkin *skin, float time_sec);

#endif
