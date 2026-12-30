// Complete 36-item CS2 arsenal (Knife + 10 Pistols + 7 SMGs + 6 Heavy + 11 Rifles/Snipers + C4).
// Damage tuned specifically for MC big-head proportions: headshots hurt hard without instant 1-tap frustration!
#ifndef WEAPONS_H
#define WEAPONS_H

#include <stdint.h>
#include "protocol.h"

typedef enum {
    WEAP_KNIFE = 0,
    // Pistols (1..10)
    WEAP_GLOCK = 1, WEAP_USPS = 2, WEAP_P2000 = 3, WEAP_DUALIES = 4, WEAP_P250 = 5,
    WEAP_FIVESEVEN = 6, WEAP_TEC9 = 7, WEAP_CZ75 = 8, WEAP_DEAGLE = 9, WEAP_R8 = 10,
    // SMGs (11..17)
    WEAP_MAC10 = 11, WEAP_MP9 = 12, WEAP_MP7 = 13, WEAP_MP5SD = 14,
    WEAP_UMP45 = 15, WEAP_P90 = 16, WEAP_BIZON = 17,
    // Heavy: Shotguns & LMGs (18..23)
    WEAP_NOVA = 18, WEAP_XM1014 = 19, WEAP_MAG7 = 20, WEAP_SAWEDOFF = 21,
    WEAP_M249 = 22, WEAP_NEGEV = 23,
    // Rifles & Snipers (24..34)
    WEAP_GALIL = 24, WEAP_FAMAS = 25, WEAP_AK47 = 26, WEAP_M4A4 = 27, WEAP_M4A1S = 28,
    WEAP_SG553 = 29, WEAP_AUG = 30, WEAP_SSG08 = 31, WEAP_AWP = 32, WEAP_G3SG1 = 33, WEAP_SCAR20 = 34,
    // Bomb (35)
    WEAP_C4 = 35
} WeaponId;

typedef enum { SLOT_MELEE = 0, SLOT_SECONDARY = 1, SLOT_PRIMARY = 2, SLOT_BOMB = 3 } WeapSlot;
typedef enum { FMODE_MELEE = 0, FMODE_SEMI, FMODE_AUTO, FMODE_BURST, FMODE_BOLT, FMODE_BOMB } FireMode;
typedef enum { OPTIC_NONE = 0, OPTIC_REFLEX = 1, OPTIC_SNIPER = 2 } OpticType;
typedef enum { WCAT_MELEE = 0, WCAT_PISTOL = 1, WCAT_SMG = 2, WCAT_HEAVY = 3, WCAT_RIFLE = 4, WCAT_SNIPER = 5, WCAT_BOMB = 6 } WeapCat;

typedef struct {
    const char *code;
    WeapSlot    slot;
    FireMode    mode;
    OpticType   optic;
    uint16_t    price;
    uint16_t    kill_reward;
    uint8_t     dmg_head;
    uint8_t     dmg_chest;
    uint8_t     dmg_stomach;
    uint8_t     dmg_leg;
    uint8_t     pellets;
    uint8_t     mag_size;
    uint8_t     max_reserve;
    uint8_t     can_scope;
    uint8_t     silenced;
    float       ads_fov;
    float       fire_interval;
    float       bolt_time;
    float       reload_time;
    float       spread_stand;
    float       spread_crouch;
    float       spread_run;
    float       spread_jump;
    float       spread_scoped;
    float       range;
    float       falloff_start;
    float       falloff_min;
    float       move_mult;
} WeaponDef;

const WeaponDef *weapon_def(int id);
int     weapon_is_primary(int id);
int     weapon_is_secondary(int id);
WeapCat weapon_category(int id);
int     weapon_damage_zone(int id, float dist, int hit_zone);
void    weapon_recoil(int id, int shot_idx, float *pitch_kick, float *yaw_kick);
float   weapon_spread_now(int id, float horiz_speed, int on_ground, int crouched, int scoped);
void    weapon_ray_dir(float yaw, float pitch, float spread, uint32_t seed, int pellet,
                       float *dx, float *dy, float *dz);

#endif
