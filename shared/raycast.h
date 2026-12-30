// Fast 3D raycast against two-slab map grid and 4-zone MC player hitboxes.
#ifndef RAYCAST_H
#define RAYCAST_H

#include "map.h"

float raycast_map(const Map *m, float ox, float oy, float oz,
                  float dx, float dy, float dz, float max_dist);

// Returns hit distance <= max_dist, or -1.0f if miss. Sets *out_zone (HIT_HEAD/CHEST/STOMACH/LEG).
float raycast_player(float ox, float oy, float oz, float dx, float dy, float dz,
                     float px, float py, float pz, int crouched, float max_dist, int *out_zone);

#endif
