// Compact MC 1m voxel map renderer (OMCV v2 & OMC3 v3) with dynamic 2048-block atlas & corner AO.
#ifndef VOXEL_MAP_H
#define VOXEL_MAP_H

#include <stdint.h>
#include "map.h"

int  voxel_map_load(const char *map_code);
void voxel_map_load_mem(int sx, int sy, int sz, float ox, float oy, float oz, float sc, const uint16_t *data);
int  voxel_map_is_loaded(void);
void voxel_map_draw(int quality);
void voxel_map_draw_shadow(void);
void voxel_map_shutdown(void);

#endif
