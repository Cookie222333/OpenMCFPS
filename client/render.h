// 3D arena renderer: procedural map blocks, remote players, pickups, tracers, FP viewmodel.
#ifndef RENDER_H
#define RENDER_H

#include "raylib.h"
#include "config.h"
#include "game_client.h"

void render_init(void);
void render_shutdown(void);
void  render_world(const ClientWorld *w, const ClientConfig *cfg, float time_sec);
float render_draw_nades(const ClientWorld *w, Vector3 cam_pos, float t);

#endif
