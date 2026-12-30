// Shared C99 Fluid & Rigid-Body Physics Engine (water buoyancy, swimming, MLG fall cushion, nade fluid & blast impulse).
#ifndef PHYSICS_H
#define PHYSICS_H

#include "map.h"
#include "sim.h"

int  phys_water_at(const VoxelCol *vc, float wx, float wy, float wz);
int  phys_water_sample(const VoxelCol *vc, float x, float y, float z, float rad, float h,
                       float *out_submerge, int *out_head_sub);
int  phys_step_water_player(PlayerSim *p, const InputCmd *in, const Map *m, float ph, float dt);
int  phys_step_nade_fluid(const VoxelCol *vc, float x, float y, float z,
                          float *vx, float *vy, float *vz, int is_molotov, float dt);
void phys_apply_blast_impulse(PlayerSim *p, float bx, float by, float bz, float radius, float power);

#endif
