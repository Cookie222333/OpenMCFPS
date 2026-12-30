// Authoritative 3D bouncing utility (HE with wall LOS, Flashbang, 15s Volumetric Smoke, 7s Molotov fire).
#ifndef NADES_H
#define NADES_H

#include "srv_state.h"

void nades_reset(SrvState *s);
void nades_throw(SrvState *s, int id, uint8_t nade_type, float yaw, float pitch);
void nades_tick(SrvState *s);
int  nades_blocks_los(const SrvState *s, float ax, float ay, float az, float bx, float by, float bz);

#endif
