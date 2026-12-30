// High-detail 12-item voxel weapon renderer: rail-mounted 3D reflex sight, natural CS2 reload & recoil.
#ifndef GUN_MODELS_H
#define GUN_MODELS_H

#include "raylib.h"
#include "mc_skin.h"
#include "protocol.h"

typedef struct {
    float recoil;      // 0..1 kickback impulse
    float recoil_x;    // lateral gun vibration
    float recoil_y;    // vertical muzzle climb impulse
    float sway_x;      // mouse-turn weapon inertia X
    float sway_y;      // mouse-turn weapon inertia Y
    float reload_t;    // 0..1 4-stage CS2 reload timeline
    float bolt_t;      // 0..1 bolt/pump cycle
    float equip_t;     // 0..1 CS2 draw/rack/knife-flip animation
    float swing_t;     // 0..1 knife slash/stab progress
    int   swing_heavy;
    float inspect_t;   // 0..1 inspect spin/tilt
    float ads_blend;   // 0..1 smooth rail-mounted reflex ADS blend
    float plant_prog;  // 0..1 C4 typing/planting progress
    float walk_bob;
    float strafe_lean; // -1..+1 dynamic lateral strafe tilt!
    float land_drop;   // 0..1 landing impact dip!
    int   muzzle_on;
    int   optic_color; // 0=red, 1=green, 2=cyan, 3=gold (projected on 3D rail glass!)
} GunAnimState;

void gun_models_init(void);
void gun_models_set_quality(int quality);
void gun_models_shutdown(void);
void gun_draw_model(int weapon_id, const GunAnimState *anim, float scale, Color tint);
void gun_draw_viewmodel(int weapon_id, const GunAnimState *anim, const McSkin *skin);

#endif
