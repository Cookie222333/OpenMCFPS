// Shared C99 3D voxel collision, half-block/stair/decor shapes & 3D DDA raycast (OMCV v2 & OMC3 v3).
#ifndef VOXEL_COL_H
#define VOXEL_COL_H

#include <stdint.h>

enum {
    VSHAPE_FULL    = 0, // full 1x1x1 voxel
    VSHAPE_SLAB_B  = 1, // bottom half-slab / bed (y: 0.0..0.5)
    VSHAPE_SLAB_T  = 2, // top half-slab / upper lintel (y: 0.5..1.0)
    VSHAPE_FENCE   = 3, // fence / iron bar / post (xz: 0.30..0.70, y: 0.0..1.0)
    VSHAPE_STAIR_N = 4, // stair ascending toward -Z
    VSHAPE_STAIR_S = 5, // stair ascending toward +Z
    VSHAPE_STAIR_E = 6, // stair ascending toward +X
    VSHAPE_STAIR_W = 7, // stair ascending toward -X
    VSHAPE_THIN    = 8, // carpet / pressure plate / trapdoor (y: 0.0..0.12)
    VSHAPE_DECOR   = 9, // non-solid plant / flower / torch (passable)
    VSHAPE_COUNT   = 10
};

#define VCELL_MAT(c)        ((uint16_t)((c) & 0x0FFFu))
#define VCELL_SHAPE(c)      ((uint8_t)(((c) >> 12) & 0xFu))
#define VCELL_MAKE(m, sh)   ((uint16_t)(((uint16_t)(m) & 0x0FFFu) | (((uint16_t)(sh) & 0xFu) << 12)))
#define VCELL_FROM_V2(b)    VCELL_MAKE((uint16_t)((b) & 0x1Fu), (uint8_t)(((b) >> 5) & 7u))
#define VMAT_CORE_WATER     32u

typedef struct {
    int       loaded;
    char      code[24];
    int       sx, sy, sz;
    float     ox, oy, oz, scale;
    uint16_t *data;
    uint8_t   water_mat[2048];
} VoxelCol;

const VoxelCol *vcol_load(const char *map_code);
int   vcol_is_water_cell(const VoxelCol *vc, int vx, int vy, int vz);
int   vcol_cell_box(const VoxelCol *vc, int vx, int vy, int vz, float out_box[6]);
int   vcol_aabb_solid(const VoxelCol *vc, float x0, float y0, float z0, float x1, float y1, float z1);
int   vcol_step_horizontal(const VoxelCol *vc, float *x, float *y, float *z,
                           float dx, float dz, float rad, float h, float step_allow);
void  vcol_step_vertical(const VoxelCol *vc, float x, float *y, float z,
                         float *vy, uint8_t *on_ground, float rad, float h, float dt);
float vcol_raycast(const VoxelCol *vc, float ox, float oy, float oz,
                   float dx, float dy, float dz, float max_dist);
float vcol_ground_y(const VoxelCol *vc, float wx, float wz, float ref_y, float rad, float h);
int   vcol_walkable_step(const VoxelCol *vc, float wx, float wz, float from_y,
                         float step_up, float rad, float h, float *out_y);

#endif
