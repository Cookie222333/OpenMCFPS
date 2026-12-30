// Client-side game state (OpenMCFPS v6: CS2 $800 economy, armor, grenades, reliable switch ack, recoil).
#ifndef GAME_CLIENT_H
#define GAME_CLIENT_H

#include <stdint.h>
#include "map.h"
#include "protocol.h"
#include "sim.h"

#define MAX_DECALS    64
#define MAX_PARTICLES 72
#define MAX_KILLFEED  5
#define INTERP_DELAY  0.10f

typedef struct {
    int     active, alive, is_bot, hurt, crouched, has_bomb, reloading, on_ground;
    uint8_t team, hp, weapon, ammo, reserve, kills, deaths;
    float   x, y, z, yaw, pitch, walk_phase, speed01, reload_anim;
    float   strafe_lean, land_squish, prev_y; // Mo' Bends smooth motion state!
    float   bot_respawn, bot_anchor_x, bot_anchor_z, bot_dir; // Aim_Botz offline target state
    char    name[NAME_LEN];
} ViewPlayer;

typedef struct { int active; uint8_t type, state; float x, y, z, vx, vy, vz, timer; } ViewNade;
typedef struct { float x, y, z, ttl, size; } BulletDecal;
typedef struct { float x, y, z, vx, vy, vz, ttl, size; uint8_t r, g, b; } FxParticle;
typedef struct { char text[96]; float ttl; } KillFeedItem;

typedef struct {
    Map          map;
    int          my_id, online;
    uint8_t      my_team, has_bomb;
    uint32_t     server_tick, render_tick;
    uint8_t      server_tick_rate;
    uint16_t     pickup_mask;
    uint8_t      match_state, game_mode, round_phase, round_num;
    uint8_t      score_t, score_ct, winner_id;
    uint8_t      bomb_state, bomb_site, action_prog;
    int8_t       bomb_carrier;
    float        bomb_x, bomb_y, bomb_z, bomb_timer;
    float        time_left;
    // CS2 economy, gear & utility synced from server
    float        buy_time;
    uint16_t     money;
    uint8_t      armor, helmet, in_buy_zone;
    uint8_t      nades_inv[4];     // [0]=HE, [1]=Flash, [2]=Smoke, [3]=Molotov
    float        flash_blind;      // 0..1 whiteout flashbang intensity
    float        spawn_prot_t;     // FFA/TDM 8s spawn protection countdown
    int          nade_count;
    ViewNade     nades[MAX_NADES];
    int          limit;
    float        cam_x, cam_y, cam_z, cam_yaw, cam_pitch;
    // Gun recoil & CS spray climb + expressive strafe roll / landing dip
    float        walk_bob, recoil, recoil_x, recoil_y, muzzle_t;
    float        sway_x, sway_y, strafe_roll, land_drop;
    // Aim_Botz practice range options & counters
    int          botz_move, botz_armor, botz_dist_idx, botz_kills, botz_hs;
    // Incoming hit flinch (mild body / strong headshot)
    float        flinch_t, flinch_amp, flinch_dir_yaw;
    int          flinch_hs;
    uint8_t      last_hit_seq;
    // 1P animations & ADS blend
    float        hit_t, hurt_t, reload_t, bolt_t, equip_t, swing_t, inspect_t, ads_blend;
    int          swing_heavy, hit_hs, reloading, scope_stage, held_nade;
    float        banner_t;
    char         banner_text[64];
    uint8_t      last_weapon;
    uint16_t     local_sw_seq;
    float        recon_err_m;
    // Spectator system (auto on death or manual [M] toggle: 1P / 3P / Free-Roam)
    int          spec_active, spec_manual, spec_mode, spec_target;
    float        spec_x, spec_y, spec_z, spec_yaw, spec_pitch;
    PlayerSim    local;
    ViewPlayer   players[MAX_PLAYERS];
    BulletDecal  decals[MAX_DECALS];
    FxParticle   parts[MAX_PARTICLES];
    KillFeedItem feed[MAX_KILLFEED];
    int          feed_count;
} ClientWorld;

void gc_init_offline(ClientWorld *w, int map_idx, uint8_t pri, uint8_t sec);
void gc_init_online(ClientWorld *w, int map_idx, uint8_t pri, uint8_t sec);
void gc_buy_item(ClientWorld *w, uint8_t item);
void gc_throw_nade(ClientWorld *w, uint8_t nade_type);
void gc_request_switch(ClientWorld *w, uint8_t target_weap);
void gc_update(ClientWorld *w, float dt, uint16_t buttons, float yaw, float pitch);

#endif
