#include "weapons.h"

#include <math.h>

// Complete 36-item CS2 arsenal with MC-proportioned damage tuning (big MC heads won't feel unfairly insta-deleted!)
// With Helmet (~0.78x): AK-47 HS = 68 dmg, M4 = 59 dmg, Deagle = 65 dmg, SSG08 = 90 dmg, AWP = 125 dmg (head) / 71 (chest).
static const WeaponDef WEAPONS[WEAP_COUNT] = {
    // code         slot            mode         optic          price  krew   hd   ch  st  lg pel mag res sc sil adsfov fire    bolt   rld    s_std    s_crh    s_run   s_jmp   s_scp    rng    f0     fmin  spd
    { "KNIFE",      SLOT_MELEE,     FMODE_MELEE, OPTIC_NONE,        0, 1500,  65, 35, 35, 35, 1,  0,   0, 0, 0, 80.0f, 0.32f, 0.00f, 0.00f, 0.0000f, 0.0000f, 0.000f, 0.000f, 0.0000f,  2.6f,  2.6f, 1.00f, 1.08f },
    // Pistols (1..10)
    { "Glock-18",   SLOT_SECONDARY, FMODE_SEMI,  OPTIC_REFLEX,      0,  300,  38, 12, 15,  9, 1, 20, 120, 1, 0, 66.0f, 0.145f,0.00f, 1.35f, 0.0038f, 0.0028f, 0.015f, 0.048f, 0.0022f, 68.0f, 22.0f, 0.68f, 1.00f },
    { "USP-S",      SLOT_SECONDARY, FMODE_SEMI,  OPTIC_REFLEX,      0,  300,  44, 14, 17, 10, 1, 12,  24, 1, 1, 64.0f, 0.165f,0.00f, 1.40f, 0.0024f, 0.0018f, 0.014f, 0.044f, 0.0014f, 74.0f, 26.0f, 0.72f, 1.00f },
    { "P2000",      SLOT_SECONDARY, FMODE_SEMI,  OPTIC_REFLEX,      0,  300,  42, 14, 17, 10, 1, 13,  52, 1, 0, 64.0f, 0.160f,0.00f, 1.40f, 0.0027f, 0.0020f, 0.015f, 0.046f, 0.0016f, 72.0f, 24.0f, 0.70f, 1.00f },
    { "Dualies",    SLOT_SECONDARY, FMODE_SEMI,  OPTIC_REFLEX,    300,  300,  36, 13, 15,  9, 1, 30, 120, 1, 0, 66.0f, 0.120f,0.00f, 2.05f, 0.0052f, 0.0040f, 0.020f, 0.056f, 0.0034f, 64.0f, 20.0f, 0.65f, 0.99f },
    { "P250",       SLOT_SECONDARY, FMODE_SEMI,  OPTIC_REFLEX,    300,  300,  48, 16, 19, 12, 1, 13,  26, 1, 0, 64.0f, 0.155f,0.00f, 1.45f, 0.0034f, 0.0024f, 0.018f, 0.052f, 0.0020f, 70.0f, 22.0f, 0.68f, 1.00f },
    { "Five-SeveN", SLOT_SECONDARY, FMODE_SEMI,  OPTIC_REFLEX,    500,  300,  50, 16, 19, 12, 1, 20, 100, 1, 0, 64.0f, 0.150f,0.00f, 1.50f, 0.0032f, 0.0022f, 0.016f, 0.050f, 0.0018f, 74.0f, 24.0f, 0.72f, 1.00f },
    { "Tec-9",      SLOT_SECONDARY, FMODE_SEMI,  OPTIC_REFLEX,    500,  300,  50, 16, 19, 12, 1, 18,  90, 1, 0, 65.0f, 0.125f,0.00f, 1.55f, 0.0040f, 0.0030f, 0.014f, 0.048f, 0.0024f, 68.0f, 22.0f, 0.68f, 1.00f },
    { "CZ75-Auto",  SLOT_SECONDARY, FMODE_AUTO,  OPTIC_REFLEX,    500,  300,  44, 14, 17, 11, 1, 12,  12, 1, 0, 64.0f, 0.100f,0.00f, 1.80f, 0.0046f, 0.0034f, 0.019f, 0.058f, 0.0028f, 66.0f, 20.0f, 0.66f, 0.99f },
    { "Deagle",     SLOT_SECONDARY, FMODE_SEMI,  OPTIC_REFLEX,    700,  300,  76, 30, 36, 22, 1,  7,  35, 1, 0, 62.0f, 0.255f,0.00f, 1.70f, 0.0030f, 0.0020f, 0.036f, 0.086f, 0.0016f, 88.0f, 34.0f, 0.78f, 0.96f },
    { "R8",         SLOT_SECONDARY, FMODE_SEMI,  OPTIC_REFLEX,    600,  300,  82, 40, 48, 28, 1,  8,   8, 1, 0, 60.0f, 0.420f,0.00f, 1.95f, 0.0020f, 0.0014f, 0.018f, 0.072f, 0.0010f, 92.0f, 40.0f, 0.84f, 0.94f },
    // SMGs (11..17)
    { "MAC-10",     SLOT_PRIMARY,   FMODE_AUTO,  OPTIC_REFLEX,   1050,  600,  34, 12, 15,  9, 1, 30, 100, 1, 0, 64.0f, 0.074f,0.00f, 1.60f, 0.0085f, 0.0066f, 0.016f, 0.044f, 0.0052f, 54.0f, 16.0f, 0.54f, 1.00f },
    { "MP9",        SLOT_PRIMARY,   FMODE_AUTO,  OPTIC_REFLEX,   1250,  600,  36, 12, 15,  9, 1, 30, 120, 1, 0, 64.0f, 0.068f,0.00f, 1.50f, 0.0072f, 0.0056f, 0.014f, 0.042f, 0.0044f, 58.0f, 18.0f, 0.56f, 1.00f },
    { "MP7",        SLOT_PRIMARY,   FMODE_AUTO,  OPTIC_REFLEX,   1500,  600,  40, 13, 16, 10, 1, 30, 120, 1, 0, 62.0f, 0.080f,0.00f, 1.70f, 0.0054f, 0.0042f, 0.015f, 0.046f, 0.0034f, 62.0f, 20.0f, 0.60f, 0.96f },
    { "MP5-SD",     SLOT_PRIMARY,   FMODE_AUTO,  OPTIC_REFLEX,   1500,  600,  38, 13, 16, 10, 1, 30, 120, 1, 1, 62.0f, 0.080f,0.00f, 1.72f, 0.0052f, 0.0040f, 0.014f, 0.045f, 0.0032f, 62.0f, 20.0f, 0.62f, 0.97f },
    { "UMP-45",     SLOT_PRIMARY,   FMODE_AUTO,  OPTIC_REFLEX,   1200,  600,  44, 15, 18, 11, 1, 25, 100, 1, 0, 62.0f, 0.092f,0.00f, 1.75f, 0.0058f, 0.0044f, 0.018f, 0.052f, 0.0036f, 60.0f, 18.0f, 0.56f, 0.95f },
    { "P90",        SLOT_PRIMARY,   FMODE_AUTO,  OPTIC_REFLEX,   2350,  300,  38, 13, 16, 10, 1, 50, 100, 1, 0, 62.0f, 0.068f,0.00f, 1.95f, 0.0066f, 0.0050f, 0.016f, 0.046f, 0.0038f, 64.0f, 20.0f, 0.62f, 0.96f },
    { "PP-Bizon",   SLOT_PRIMARY,   FMODE_AUTO,  OPTIC_REFLEX,   1400,  600,  34, 11, 14,  8, 1, 64, 120, 1, 0, 64.0f, 0.080f,0.00f, 1.90f, 0.0074f, 0.0058f, 0.016f, 0.046f, 0.0046f, 56.0f, 17.0f, 0.56f, 0.98f },
    // Heavy: Shotguns & LMGs (18..23)
    { "Nova",       SLOT_PRIMARY,   FMODE_BOLT,  OPTIC_REFLEX,   1050,  900,  26, 11, 13,  8, 9,  8,  32, 1, 0, 66.0f, 0.880f,0.46f, 2.15f, 0.0440f, 0.0380f, 0.056f, 0.088f, 0.0320f, 34.0f, 11.0f, 0.36f, 0.92f },
    { "XM1014",     SLOT_PRIMARY,   FMODE_SEMI,  OPTIC_REFLEX,   2000,  900,  22,  9, 11,  7, 7,  7,  32, 1, 0, 66.0f, 0.350f,0.00f, 2.05f, 0.0520f, 0.0450f, 0.064f, 0.096f, 0.0380f, 32.0f, 10.0f, 0.35f, 0.91f },
    { "MAG-7",      SLOT_PRIMARY,   FMODE_BOLT,  OPTIC_REFLEX,   1300,  900,  28, 12, 14,  9, 8,  5,  32, 1, 0, 66.0f, 0.840f,0.44f, 1.85f, 0.0480f, 0.0420f, 0.058f, 0.068f, 0.0340f, 30.0f,  9.0f, 0.34f, 0.93f },
    { "Sawed-Off",  SLOT_PRIMARY,   FMODE_BOLT,  OPTIC_REFLEX,   1100,  900,  28, 12, 14,  9, 8,  7,  32, 1, 0, 68.0f, 0.850f,0.48f, 2.10f, 0.0600f, 0.0540f, 0.072f, 0.105f, 0.0460f, 26.0f,  8.0f, 0.30f, 0.91f },
    { "M249",       SLOT_PRIMARY,   FMODE_AUTO,  OPTIC_REFLEX,   5200,  300,  52, 19, 23, 14, 1,100, 200, 1, 0, 60.0f, 0.080f,0.00f, 2.80f, 0.0046f, 0.0032f, 0.042f, 0.098f, 0.0030f,110.0f, 40.0f, 0.82f, 0.82f },
    { "Negev",      SLOT_PRIMARY,   FMODE_AUTO,  OPTIC_REFLEX,   1700,  300,  46, 17, 20, 12, 1,150, 200, 1, 0, 60.0f, 0.075f,0.00f, 2.95f, 0.0068f, 0.0048f, 0.046f, 0.105f, 0.0036f,108.0f, 38.0f, 0.80f, 0.80f },
    // Rifles & Snipers (24..34)
    { "Galil AR",   SLOT_PRIMARY,   FMODE_AUTO,  OPTIC_REFLEX,   1800,  300,  60, 18, 22, 14, 1, 35,  90, 1, 0, 58.0f, 0.090f,0.00f, 1.85f, 0.0026f, 0.0018f, 0.036f, 0.090f, 0.0015f,112.0f, 42.0f, 0.84f, 0.91f },
    { "FAMAS",      SLOT_PRIMARY,   FMODE_BURST, OPTIC_REFLEX,   2050,  300,  62, 18, 22, 14, 1, 25,  90, 1, 0, 58.0f, 0.068f,0.00f, 1.75f, 0.0022f, 0.0014f, 0.034f, 0.084f, 0.0012f,115.0f, 44.0f, 0.85f, 0.92f },
    { "AK-47",      SLOT_PRIMARY,   FMODE_AUTO,  OPTIC_REFLEX,   2700,  300,  78, 21, 25, 16, 1, 30,  90, 1, 0, 58.0f, 0.100f,0.00f, 1.85f, 0.0018f, 0.0012f, 0.042f, 0.096f, 0.0010f,124.0f, 48.0f, 0.90f, 0.90f },
    { "M4A4",       SLOT_PRIMARY,   FMODE_AUTO,  OPTIC_REFLEX,   3100,  300,  68, 19, 23, 14, 1, 30,  90, 1, 0, 56.0f, 0.090f,0.00f, 1.80f, 0.0016f, 0.0010f, 0.036f, 0.088f, 0.0009f,124.0f, 48.0f, 0.88f, 0.91f },
    { "M4A1-S",     SLOT_PRIMARY,   FMODE_AUTO,  OPTIC_REFLEX,   2900,  300,  70, 20, 24, 15, 1, 20,  80, 1, 1, 56.0f, 0.100f,0.00f, 1.75f, 0.0014f, 0.0009f, 0.033f, 0.084f, 0.0007f,124.0f, 48.0f, 0.88f, 0.92f },
    { "SG 553",     SLOT_PRIMARY,   FMODE_AUTO,  OPTIC_REFLEX,   3000,  300,  76, 21, 25, 16, 1, 30,  90, 1, 0, 44.0f, 0.110f,0.00f, 1.95f, 0.0016f, 0.0010f, 0.040f, 0.094f, 0.0006f,130.0f, 52.0f, 0.90f, 0.88f },
    { "AUG",        SLOT_PRIMARY,   FMODE_AUTO,  OPTIC_REFLEX,   3300,  300,  74, 20, 24, 15, 1, 30,  90, 1, 0, 44.0f, 0.100f,0.00f, 1.95f, 0.0015f, 0.0009f, 0.036f, 0.088f, 0.0006f,130.0f, 52.0f, 0.90f, 0.89f },
    { "SSG 08",     SLOT_PRIMARY,   FMODE_BOLT,  OPTIC_SNIPER,   1700,  300, 128, 68, 82, 48, 1, 10,  90, 1, 0, 26.0f, 1.250f,0.72f, 2.10f, 0.0320f, 0.0220f, 0.044f, 0.018f, 0.0003f,155.0f, 85.0f, 0.94f, 0.94f },
    { "AWP",        SLOT_PRIMARY,   FMODE_BOLT,  OPTIC_SNIPER,   4750,  100, 255,148,175, 86, 1,  5,  30, 1, 0, 22.0f, 1.450f,0.88f, 2.40f, 0.0780f, 0.0620f, 0.060f, 0.128f, 0.0002f,180.0f,120.0f, 0.96f, 0.84f },
    { "G3SG1",      SLOT_PRIMARY,   FMODE_AUTO,  OPTIC_SNIPER,   5000,  300, 100, 44, 52, 32, 1, 20,  90, 1, 0, 26.0f, 0.250f,0.00f, 2.55f, 0.0560f, 0.0420f, 0.062f, 0.118f, 0.0006f,160.0f, 90.0f, 0.92f, 0.86f },
    { "SCAR-20",    SLOT_PRIMARY,   FMODE_AUTO,  OPTIC_SNIPER,   5000,  300, 100, 44, 52, 32, 1, 20,  90, 1, 0, 26.0f, 0.250f,0.00f, 2.55f, 0.0560f, 0.0420f, 0.062f, 0.118f, 0.0006f,160.0f, 90.0f, 0.92f, 0.86f },
    // Bomb (35)
    { "C4",         SLOT_BOMB,      FMODE_BOMB,  OPTIC_NONE,        0,    0,   0,  0,  0,  0, 0,  0,   0, 0, 0, 80.0f, 0.500f,0.00f, 0.00f, 0.0000f, 0.0000f, 0.000f, 0.000f, 0.0000f,  2.0f,  2.0f, 1.00f, 1.04f }
};

static const float AK_YAW[16] = {
     0.000f, 0.002f,-0.004f, 0.006f, 0.012f, 0.016f, 0.014f, 0.005f,
    -0.010f,-0.016f,-0.018f,-0.014f,-0.006f, 0.007f, 0.014f, 0.010f
};
static const float M4_YAW[16] = {
     0.000f, 0.001f,-0.002f, 0.003f, 0.006f, 0.009f, 0.008f, 0.003f,
    -0.005f,-0.009f,-0.011f,-0.008f,-0.004f, 0.004f, 0.009f, 0.006f
};
static const float SMG_YAW[12] = {
     0.000f,-0.003f, 0.004f, 0.007f, 0.006f,-0.002f,
    -0.008f,-0.009f,-0.004f, 0.005f, 0.008f, 0.003f
};

const WeaponDef *weapon_def(int id) { return &WEAPONS[(id >= 0 && id < WEAP_COUNT) ? id : WEAP_AK47]; }
int weapon_is_primary(int id)       { return id >= WEAP_MAC10 && id <= WEAP_SCAR20; }
int weapon_is_secondary(int id)     { return id >= WEAP_GLOCK && id <= WEAP_R8; }

WeapCat weapon_category(int id)
{
    if (id == WEAP_KNIFE) return WCAT_MELEE;
    if (id == WEAP_C4) return WCAT_BOMB;
    if (id <= WEAP_R8) return WCAT_PISTOL;
    if (id <= WEAP_BIZON) return WCAT_SMG;
    if (id <= WEAP_NEGEV) return WCAT_HEAVY;
    if (id <= WEAP_AUG) return WCAT_RIFLE;
    return WCAT_SNIPER;
}

int weapon_damage_zone(int id, float dist, int hit_zone)
{
    const WeaponDef *w = weapon_def(id);
    if (w->mode == FMODE_BOMB) return 0;
    int base = w->dmg_chest;
    if (hit_zone == HIT_HEAD) base = w->dmg_head;
    else if (hit_zone == HIT_STOMACH) base = w->dmg_stomach;
    else if (hit_zone == HIT_LEG) base = w->dmg_leg;

    float ratio = 1.0f;
    if (dist > w->falloff_start && w->range > w->falloff_start) {
        float t = (dist - w->falloff_start) / (w->range - w->falloff_start);
        if (t > 1.0f) t = 1.0f;
        ratio = 1.0f - t * (1.0f - w->falloff_min);
    }
    int res = (int)((float)base * ratio + 0.5f);
    return res < 1 ? 1 : res;
}

void weapon_recoil(int id, int shot_idx, float *pitch_kick, float *yaw_kick)
{
    WeapCat cat = weapon_category(id);
    float pk = 0.012f, yk = 0.0f;
    if (shot_idx < 0) shot_idx = 0;

    if (id == WEAP_DEAGLE || id == WEAP_R8) { pk = 0.052f; yk = (shot_idx & 1) ? 0.005f : -0.005f; }
    else if (id == WEAP_AWP) { pk = 0.072f; }
    else if (id == WEAP_SSG08) { pk = 0.044f; }
    else if (id == WEAP_G3SG1 || id == WEAP_SCAR20) { pk = 0.030f; yk = (shot_idx & 1) ? 0.004f : -0.004f; }
    else if (cat == WCAT_PISTOL) { pk = 0.013f; yk = (shot_idx & 1) ? 0.002f : -0.002f; }
    else if (cat == WCAT_SMG) { pk = shot_idx < 8 ? 0.010f : 0.0045f; yk = SMG_YAW[shot_idx % 12]; }
    else if (id >= WEAP_NOVA && id <= WEAP_SAWEDOFF) { pk = 0.058f; }
    else if (id == WEAP_M249 || id == WEAP_NEGEV) { pk = shot_idx < 10 ? 0.016f : 0.004f; yk = AK_YAW[shot_idx % 16] * 1.1f; }
    else if (id == WEAP_AK47) { pk = shot_idx < 7 ? 0.021f : 0.0065f; yk = AK_YAW[shot_idx % 16]; }
    else if (cat == WCAT_RIFLE) { pk = shot_idx < 8 ? 0.014f : 0.005f; yk = M4_YAW[shot_idx % 16]; }
    else { pk = 0.0f; }
    if (pitch_kick) *pitch_kick = pk;
    if (yaw_kick) *yaw_kick = yk;
}

float weapon_spread_now(int id, float horiz_speed, int on_ground, int crouched, int scoped)
{
    const WeaponDef *w = weapon_def(id);
    if (w->mode == FMODE_MELEE || w->mode == FMODE_BOMB) return 0.0f;
    float base = (scoped && w->can_scope) ? w->spread_scoped :
                 (crouched ? w->spread_crouch : w->spread_stand);
    if (w->optic == OPTIC_SNIPER && !scoped) base = crouched ? w->spread_crouch : w->spread_stand;

    float max_spd = 6.8f * w->move_mult;
    float ratio = horiz_speed / (max_spd > 0.1f ? max_spd : 6.8f);
    if (ratio > 1.0f) ratio = 1.0f;
    float move_err = 0.0f;
    if (ratio > 0.28f) {
        float norm = (ratio - 0.28f) / 0.72f;
        float target_run = (w->optic == OPTIC_SNIPER && !scoped) ? 0.115f : w->spread_run;
        if (scoped && w->optic == OPTIC_REFLEX) target_run *= 0.80f;
        float add = target_run - base;
        if (add > 0.0f) move_err = add * powf(norm, 1.5f);
    }
    return base + move_err + (on_ground ? 0.0f : w->spread_jump);
}

static float hash_f(uint32_t s)
{
    s ^= s >> 16; s *= 0x7feb352du; s ^= s >> 15; s *= 0x846ca68bu; s ^= s >> 16;
    return ((float)(s & 0xFFFFu) / 32767.5f) - 1.0f;
}

void weapon_ray_dir(float yaw, float pitch, float spread, uint32_t seed, int pellet,
                    float *dx, float *dy, float *dz)
{
    float cp = cosf(pitch);
    float fx = sinf(yaw) * cp, fy = sinf(pitch), fz = cosf(yaw) * cp;
    float rx = -cosf(yaw), rz = sinf(yaw);
    float ux = -sinf(yaw) * sinf(pitch), uy = cp, uz = -cosf(yaw) * sinf(pitch);
    float sx = 0.0f, sy = 0.0f;
    if (spread > 0.0f) {
        uint32_t k = seed * 2654435761u + (uint32_t)pellet * 2246822519u;
        sx = hash_f(k) * spread;
        sy = hash_f(k ^ 0x9e3779b9u) * spread;
    }
    float vx = fx + rx * sx + ux * sy, vy = fy + uy * sy, vz = fz + rz * sx + uz * sy;
    float len = sqrtf(vx * vx + vy * vy + vz * vz);
    if (len < 1e-6f) len = 1.0f;
    *dx = vx / len; *dy = vy / len; *dz = vz / len;
}
