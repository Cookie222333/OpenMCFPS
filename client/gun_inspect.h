// Multi-stage CS2-style weapon inspect animations for pistols, SMGs, rifles, heavy guns, snipers & C4.
#ifndef GUN_INSPECT_H
#define GUN_INSPECT_H

typedef struct {
    float px, py, pz;
    float rx, ry, rz;
    float gun_rx;     // gun-only spin (detached from arm so hand never flips over camera!)
    float bolt_z, mag_y;
    float lh_dx, lh_dy, lh_dz, lh_drx, lh_dry;
    float rh_dy, rh_drx;
} GunInspectPose;

void gun_eval_inspect(int weapon_id, float inspect_t, GunInspectPose *out);

#endif
