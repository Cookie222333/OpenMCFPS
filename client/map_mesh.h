// Batched GPU map mesh builder (face culling, vertex AO, normals for GLSL sunlight + props).
#ifndef MAP_MESH_H
#define MAP_MESH_H

#include "map.h"

void map_mesh_build(const Map *m);
void map_mesh_draw(const Map *m, int quality, float time_sec);
void map_mesh_shutdown(void);

#endif
