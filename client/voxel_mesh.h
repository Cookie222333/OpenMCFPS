// High-detail voxel cuboid weapon baker with 512x512 brushed-metal / walnut / knurl PBR texture atlas.
#ifndef VOXEL_MESH_H
#define VOXEL_MESH_H

#include <stdint.h>
#include "raylib.h"

#define VM_MAX_BONES 3

typedef struct {
    uint8_t bone;            // 0=body, 1=slide/bolt/pump, 2=mag
    float   x0, y0, z0;
    float   x1, y1, z1;
    uint8_t r, g, b;
    uint8_t detail;          // 0=metal, 2=wood grain, 3=grip knurl, 4=emissive, 5=rail, 6=vented metal
} VoxelBox;

typedef struct {
    Model models[VM_MAX_BONES];
    int   valid[VM_MAX_BONES];
} VoxelWeapon;

void vm_atlas_init(int quality);
void vm_atlas_shutdown(void);
Texture2D vm_atlas_tex(void);
void vm_bake(VoxelWeapon *out, const VoxelBox *boxes, int count, float unit_scale);
void vm_free(VoxelWeapon *vw);

#endif
