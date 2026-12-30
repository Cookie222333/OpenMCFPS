// Grid A* pathfinder for server AI bots (understands stairs, tunnels, bridges).
#ifndef NAV_H
#define NAV_H

#include "map.h"

#define NAV_MAX_PATH 48

typedef struct {
    int count;
    int gx[NAV_MAX_PATH];
    int gz[NAV_MAX_PATH];
} NavPath;

// Finds a walkable grid path from (sx,sz) at height sy to (tx,tz). Returns 1 on success.
int nav_find_path(const Map *m, int sx, int sz, float sy, int tx, int tz, NavPath *out);

#endif
