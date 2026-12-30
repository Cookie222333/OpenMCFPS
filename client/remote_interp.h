// Remote player 100ms interpolation buffer (client-side).
#ifndef REMOTE_INTERP_H
#define REMOTE_INTERP_H

#include <stdint.h>
#include "game_client.h"

void rinterp_reset(void);
void rinterp_clear(int id);
void rinterp_push(int id, double now, uint32_t tick, float x, float y, float z,
                  float yaw, float pitch, int alive);
void rinterp_apply(ClientWorld *w, double now);

#endif
