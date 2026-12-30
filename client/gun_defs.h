// Internal voxel weapon builder & table interface shared by gun_defs_a/b/c.c.
#ifndef GUN_DEFS_H
#define GUN_DEFS_H

#include "voxel_mesh.h"

#define VX(bn, x0,y0,z0, x1,y1,z1, r,g,b)    { bn, x0,y0,z0, x1,y1,z1, r,g,b, 0 }
#define VXM(bn,x0,y0,z0, x1,y1,z1, r,g,b, d) { bn, x0,y0,z0, x1,y1,z1, r,g,b, d }

typedef struct {
    VoxelBox buf[96];
    int      n;
} VxBuild;

static inline void vxb_add(VxBuild *b, int bone, float x0, float y0, float z0,
                           float x1, float y1, float z1, int r, int g, int bl, int d)
{
    if (b->n >= 96) return;
    b->buf[b->n++] = (VoxelBox){ bone, x0, y0, z0, x1, y1, z1, (unsigned char)r, (unsigned char)g, (unsigned char)bl, d };
}

void gun_defs_get(int id, const VoxelBox **out_boxes, int *out_count,
                  float *out_muzzle_y, float *out_muzzle_z, float *out_unit,
                  float *out_optic_y, float *out_optic_z);

#endif
