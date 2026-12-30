// Client-side transient FX: bullet decals, shell casings, impact sparks, kill feed, anim timers.
#ifndef FX_H
#define FX_H

#include "game_client.h"

void fx_push_decal(ClientWorld *w, float hx, float hy, float hz);
void fx_spawn_burst(ClientWorld *w, float x, float y, float z, int count,
                    uint8_t r, uint8_t g, uint8_t b, float sz);
void fx_spawn_shell(ClientWorld *w, float x, float y, float z, float yaw);
void fx_push_feed(ClientWorld *w, const char *txt);
void fx_step(ClientWorld *w, float dt);

#endif
