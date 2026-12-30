// Map Engine v3: 64x64 multi-level tactical MC grid with bridges, ramps, landmarks & BFS verify.
#ifndef MAP_H
#define MAP_H

#include <stdint.h>
#include "protocol.h"
#include "voxel_col.h"

#define MAP_MAX_W      64
#define MAP_MAX_H      64
#define MAP_MAX_SPAWNS 24
#define MAP_MAX_PROPS  192
#define MAP_CELL_SIZE  2.0f
#define MAP_CS(m)      (((m)->cell_size > 0.1f) ? (m)->cell_size : MAP_CELL_SIZE)

typedef enum {
    THEME_SAND   = 0,
    THEME_MIRAGE = 1,
    THEME_ICE    = 2,
    THEME_ARENA  = 3,
    THEME_COUNT  = 4
} MapTheme;

typedef enum {
    MAT_WALL     = 0,
    MAT_CRATE    = 1,
    MAT_PILLAR   = 2,
    MAT_STEP     = 3,
    MAT_WOOD     = 4,
    MAT_TRIM     = 5,
    MAT_CONCRETE = 6
} CellMat;

typedef enum {
    PROP_CANOPY  = 0,
    PROP_LANTERN = 1,
    PROP_BARREL  = 2,
    PROP_SIGN_A  = 3,
    PROP_SIGN_B  = 4,
    PROP_CAR     = 5,
    PROP_PALM    = 6,
    PROP_ARCH    = 7
} PropType;

typedef enum { PICKUP_HEALTH = 0, PICKUP_AMMO = 1 } PickupType;

typedef struct {
    uint8_t low_dm;       // solid from y=0 to low_dm*0.1 m
    uint8_t ceil_bot_dm;  // bridge/tunnel ceiling bottom
    uint8_t ceil_top_dm;  // bridge/tunnel ceiling top (walkable if <=3.6m)
    uint8_t mat;          // CellMat
    uint8_t floor_mat;    // 0=TEX_FLOOR, 1=TEX_CONCRETE
} MapCell;

typedef struct {
    float   x, y, z, yaw;
    uint8_t team;         // TEAM_T, TEAM_CT, or 2 (neutral)
} SpawnPoint;

typedef struct {
    float      x, y, z;
    PickupType type;
} MapPickup;

typedef struct {
    float    x, y, z;
    PropType type;
    uint8_t  rot;
} MapProp;

typedef struct {
    float x, y, z;
    float radius;
    int   valid;
} BombSite;

typedef struct {
    int        index;
    char       code[24];
    MapTheme   theme;
    int        w, h;
    float      cell_size;     // world meters per radar/nav grid cell (default 2.0m; 3.0m for 1.5x scaled maps)
    MapCell    cells[MAP_MAX_H][MAP_MAX_W];
    int        spawn_count;
    SpawnPoint spawns[MAP_MAX_SPAWNS];
    int        pickup_count;
    MapPickup  pickups[MAX_PICKUPS];
    int        prop_count;
    MapProp    props[MAP_MAX_PROPS];
    BombSite   sites[2];      // 0=A, 1=B
    BombSite   buy_zones[2];  // 0=TEAM_T buy zone, 1=TEAM_CT buy zone
    const VoxelCol *vcol;     // optional true-3D .omcv voxel collision (shared by client & server)
} Map;

int         map_count(void);
const char *map_code(int index);
void        map_scan_custom(void);
int         map_register_custom(const char *code);
int         map_load(Map *m, int index);
MapCell     map_cell(const Map *m, int gx, int gz);
float       map_low_h(const Map *m, int gx, int gz);
int         map_is_walkable_step(const Map *m, int gx, int gz, float from_y, float *out_y);
int         map_in_bomb_site(const Map *m, float x, float y, float z);
int         map_in_buy_zone(const Map *m, int team, float x, float z);
int         map_verify_connectivity(const Map *m, char *err_buf, int err_cap);

#endif
