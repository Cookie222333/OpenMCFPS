// Shared deterministic FPS movement with CS-style counter-strafing and crouch.
#ifndef SIM_H
#define SIM_H

#include <stdint.h>
#include "map.h"
#include "weapons.h"

#define PLAYER_RADIUS      0.38f
#define PLAYER_HEIGHT      1.80f
#define PLAYER_CROUCH_H    1.35f
#define PLAYER_EYE_HEIGHT  1.58f
#define PLAYER_CROUCH_EYE  1.16f
#define PLAYER_MAX_HP      100
#define MOVE_SPEED         6.8f
#define JUMP_VEL           7.6f
#define GRAVITY            19.5f
#define STEP_HEIGHT        0.62f

typedef struct {
    uint32_t seq;
    uint32_t render_tick;
    uint16_t buttons;
    uint8_t  want_weapon;
    float    yaw;
    float    pitch;
    float    dt;
} InputCmd;

typedef struct {
    float   x, y, z;
    float   vx, vy, vz;
    float   yaw, pitch;
    uint8_t on_ground;
    uint8_t crouched;
    uint8_t alive;
    uint8_t hp;
    uint8_t weapon;
    uint8_t primary_weap;
    uint8_t secondary_weap;
    uint8_t scoped;
    uint8_t burst_left;
    uint8_t ammo[WEAP_COUNT];
    uint8_t reserve[WEAP_COUNT];
    float   fire_cd;
    float   bolt_cd;
    float   reload_cd;
    uint8_t prev_fire;
} PlayerSim;

void  sim_spawn(PlayerSim *p, const SpawnPoint *sp, uint8_t primary, uint8_t secondary);
void  sim_step_move(PlayerSim *p, const InputCmd *in, const Map *m);
float sim_eye_h(const PlayerSim *p);

#endif
