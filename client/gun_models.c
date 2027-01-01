#include "gun_models.h"

#include <math.h>
#include <stddef.h>
#include "gun_defs.h"
#include "gun_inspect.h"
#include "mc_model.h"
#include "rlgl.h"
#include "weapons.h"

static VoxelWeapon weapons[WEAP_COUNT];
static float muzzle_y[WEAP_COUNT], muzzle_z[WEAP_COUNT];
static float opt_y[WEAP_COUNT], opt_z[WEAP_COUNT];
static int   gm_ready = 0;

static float clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
static float smooth(float t)  { t = clamp01(t); return t * t * (3.0f - 2.0f * t); }

static Color optic_dot_color(int idx)
{
    static const unsigned char C[4][3] = {
        { 255, 42, 38 }, { 48, 255, 102 }, { 48, 224, 255 }, { 255, 206, 48 }
    };
    int k = ((idx % 4) + 4) % 4;
    return (Color){ C[k][0], C[k][1], C[k][2], 255 };
}

void gun_models_init(void)
{
    if (gm_ready) return;
    vm_atlas_init(3);
    for (int i = 0; i < WEAP_COUNT; i++) {
        const VoxelBox *boxes = NULL; int count = 0; float unit = 0.02f;
        gun_defs_get(i, &boxes, &count, &muzzle_y[i], &muzzle_z[i], &unit, &opt_y[i], &opt_z[i]);
        vm_bake(&weapons[i], boxes, count, unit);
    }
    gm_ready = 1;
}

void gun_models_set_quality(int quality)
{
    if (!gm_ready) return;
    vm_atlas_init(quality);
    Texture2D atl = vm_atlas_tex();
    for (int i = 0; i < WEAP_COUNT; i++)
        for (int b = 0; b < VM_MAX_BONES; b++)
            if (weapons[i].valid[b])
                weapons[i].models[b].materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = atl;
}

void gun_models_shutdown(void)
{
    if (!gm_ready) return;
    for (int i = 0; i < WEAP_COUNT; i++) vm_free(&weapons[i]);
    vm_atlas_shutdown();
    gm_ready = 0;
}

static void eval_reload(float t, float *mag_y, float *mag_z, float *mag_rx, float *bolt_z, float *slap_kick)
{
    *mag_y = *mag_z = *mag_rx = *bolt_z = *slap_kick = 0.0f;
    if (t <= 0.0f) return;
    if (t < 0.20f) return;
    if (t < 0.48f) {
        float p = smooth((t - 0.20f) / 0.28f);
        *mag_y = -p * 0.22f; *mag_z = p * 0.03f; *mag_rx = -p * 18.0f;
    } else if (t < 0.76f) {
        float p = smooth((t - 0.48f) / 0.28f);
        *mag_y = -(1.0f - p) * 0.22f; *mag_z = (1.0f - p) * 0.03f; *mag_rx = -(1.0f - p) * 16.0f;
        if (t > 0.71f) *slap_kick = sinf((t - 0.71f) / 0.07f * 3.14159f);
    } else {
        float p = (t - 0.76f) / 0.24f;
        float rack = (p < 0.45f) ? smooth(p / 0.45f) : (1.0f - smooth((p - 0.45f) / 0.55f));
        *bolt_z = -rack * 0.10f;
    }
}

void gun_draw_model(int id, const GunAnimState *a, float scale, Color tint)
{
    if (!gm_ready || id < 0 || id >= WEAP_COUNT) return;
    const VoxelWeapon *vw = &weapons[id];
    const WeaponDef *wd = weapon_def(id);
    WeapCat cat = weapon_category(id);

    float b1_z = 0.0f, b1_rz = 0.0f, b2_y = 0.0f, b2_z = 0.0f, b2_rx = 0.0f, slap = 0.0f;
    if (a) {
        if ((id == WEAP_NOVA || id == WEAP_MAG7 || id == WEAP_SAWEDOFF) && a->bolt_t > 0.0f)
            b1_z = -sinf(a->bolt_t * 3.14159f) * 0.11f;
        else if ((id == WEAP_AWP || id == WEAP_SSG08) && a->bolt_t > 0.0f) {
            float s = sinf(a->bolt_t * 3.14159f);
            b1_z = -s * 0.085f; b1_rz = -s * 64.0f;
        } else b1_z = -a->recoil * 0.055f;

        if (a->equip_t > 0.15f && a->equip_t < 0.65f && cat >= WCAT_SMG && cat <= WCAT_SNIPER)
            b1_z -= sinf((a->equip_t - 0.15f) / 0.50f * 3.14159f) * 0.08f;
        if (a->reload_t > 0.0f) {
            float rb = 0.0f;
            eval_reload(a->reload_t, &b2_y, &b2_z, &b2_rx, &rb, &slap);
            b1_z += rb;
        } else if (a->inspect_t > 0.0f && id != WEAP_KNIFE && id != WEAP_C4) {
            GunInspectPose ip; gun_eval_inspect(id, a->inspect_t, &ip);
            b1_z += ip.bolt_z; b2_y += ip.mag_y;
        }
    }

    rlPushMatrix();
    rlScalef(scale, scale, scale);
    if (vw->valid[0]) DrawModel(vw->models[0], (Vector3){ 0, 0, 0 }, 1.0f, tint);
    if (vw->valid[1]) {
        rlPushMatrix();
        rlTranslatef(0, 0, b1_z); rlRotatef(b1_rz, 0, 0, 1);
        DrawModel(vw->models[1], (Vector3){ 0, 0, 0 }, 1.0f, tint);
        rlPopMatrix();
    }
    if (vw->valid[2]) {
        rlPushMatrix();
        rlTranslatef(0, b2_y, b2_z); rlRotatef(b2_rx, 1, 0, 0);
        DrawModel(vw->models[2], (Vector3){ 0, 0, 0 }, 1.0f, tint);
        rlPopMatrix();
    }

    // Ultra-slim frameless 3D rail-mounted reflex optic + needle-fine pinpoint dot!
    // Moves and recoils with the 3D weapon, NEVER covers the enemy's head!
    if (wd->optic == OPTIC_REFLEX && a && id != WEAP_DUALIES) {
        float oy = opt_y[id], oz = opt_z[id];
        Color dot = optic_dot_color(a->optic_color);
        Color frame = { 30, 34, 42, 235 };
        float gw = (cat == WCAT_PISTOL) ? 0.030f : 0.038f;
        float gh = (cat == WCAT_PISTOL) ? 0.021f : 0.027f;
        float ft = 0.0012f; // razor-thin sleek bezel!
        DrawCube((Vector3){ -gw * 0.5f, oy, oz }, ft, gh, 0.0028f, frame);
        DrawCube((Vector3){  gw * 0.5f, oy, oz }, ft, gh, 0.0028f, frame);
        DrawCube((Vector3){ 0.0f, oy + gh * 0.5f, oz }, gw + ft, ft * 0.85f, 0.0028f, frame);
        DrawCube((Vector3){ 0.0f, oy - gh * 0.5f, oz }, gw + ft, ft * 1.4f,  0.0040f, frame);
        DrawCube((Vector3){ 0.0f, oy, oz }, gw - ft, gh - ft, 0.0010f, (Color){ 136, 212, 255, 22 });
        // Flush batch so depth-test disable strictly applies ONLY to the crisp needle-fine glowing dot!
        rlDrawRenderBatchActive();
        rlDisableDepthTest();
        float ds = (a->ads_blend > 0.5f) ? 0.0018f : 0.0024f;
        DrawCube((Vector3){ 0.0f, oy, oz - 0.0018f }, ds * 1.9f, ds * 1.9f, 0.0010f, (Color){ dot.r, dot.g, dot.b, 85 });
        DrawCube((Vector3){ 0.0f, oy, oz - 0.0020f }, ds, ds, 0.0010f, dot);
        rlDrawRenderBatchActive();
        rlEnableDepthTest();
    }

    if (a && a->muzzle_on && id != WEAP_KNIFE && id != WEAP_C4) {
        Vector3 mp = { 0, muzzle_y[id], muzzle_z[id] };
        DrawCube(mp, 0.072f, 0.020f, 0.052f, (Color){ 255, 224, 108, 240 });
        DrawCube(mp, 0.020f, 0.072f, 0.052f, (Color){ 255, 224, 108, 240 });
        DrawCube((Vector3){ 0, mp.y, mp.z + 0.03f }, 0.024f, 0.024f, 0.10f, WHITE);
    }
    rlPopMatrix();
}

void gun_draw_viewmodel(int id, const GunAnimState *a, const McSkin *skin)
{
    const WeaponDef *wd = weapon_def(id);
    WeapCat cat = weapon_category(id);
    if (wd->optic == OPTIC_SNIPER && a->ads_blend > 0.05f) return;

    Camera3D vm = { {0, 0, 0}, {0, 0, 1}, {0, 1, 0}, 58.0f, CAMERA_PERSPECTIVE };
    float ads = (wd->optic == OPTIC_REFLEX && id != WEAP_DUALIES) ? smooth(a->ads_blend) : 0.0f;
    float bs = 1.0f - ads * 0.84f;
    // Expressive figure-8 walk bob + dynamic strafe tilt + landing dip!
    float bob_x = cosf(a->walk_bob) * 0.014f * bs - a->strafe_lean * 0.024f * bs;
    float bob_y = fabsf(sinf(a->walk_bob)) * 0.016f * bs + a->land_drop * 0.055f * bs;

    float kick_z  = a->recoil * (ads > 0.5f ? 0.028f : 0.062f);
    float kick_y  = a->recoil_y * (ads > 0.5f ? 0.005f : 0.018f);
    float kick_x  = a->recoil_x * (ads > 0.5f ? 0.004f : 0.014f);
    float kick_rx = -(a->recoil * 10.5f + a->recoil_y * 7.2f) * (1.0f - ads * 0.55f);
    float kick_rz = a->recoil_x * 6.5f - a->strafe_lean * 7.5f * bs;

    // Per-category tactical equip flourish (pistols flick up, snipers heave sideways, rifles rack bolt smoothly!)
    float eq = smooth(a->equip_t), eq_b = sinf(a->equip_t * 3.14159f) * a->equip_t;
    float eq_y = -eq * 0.20f + eq_b * 0.028f;
    float eq_rx = (cat == WCAT_PISTOL) ? (eq * 36.0f - eq_b * 12.0f) : (cat == WCAT_SNIPER ? (eq * 18.0f) : (eq * 26.0f - eq_b * 8.0f));
    float eq_rz = (cat == WCAT_PISTOL) ? (-eq * 18.0f) : (cat == WCAT_SNIPER ? (eq * 28.0f) : (eq * 14.0f));

    // Ergonomic CS2 reload tilt
    float rld_rx = 0, rld_ry = 0, rld_rz = 0, rld_py = 0, rld_px = 0;
    float lh_x = 0.115f, lh_y = -0.105f, lh_z = 0.03f, lh_ry = -44.0f, lh_rx = 16.0f;
    if (a->reload_t > 0.0f && id != WEAP_KNIFE && id != WEAP_C4) {
        float rt = a->reload_t, mag_y, mag_z, mag_rx, bolt_z, slap;
        eval_reload(rt, &mag_y, &mag_z, &mag_rx, &bolt_z, &slap);
        float tilt = (rt < 0.18f) ? smooth(rt / 0.18f) : (rt > 0.86f ? (1.0f - smooth((rt - 0.86f) / 0.14f)) : 1.0f);
        rld_px = 0.028f * tilt; rld_py = 0.038f * tilt + slap * 0.022f;
        rld_rx = -12.0f * tilt - slap * 6.5f; rld_ry = -7.0f * tilt; rld_rz = 15.0f * tilt;
        if (rt < 0.76f) { lh_x = 0.055f; lh_y = -0.095f + mag_y * 0.55f; lh_z = 0.05f + mag_z * 0.45f; lh_ry = -30.0f; lh_rx = 22.0f + mag_rx * 0.3f; }
        else { float rack = sinf((rt - 0.76f) / 0.24f * 3.14159f); lh_x = 0.06f; lh_y = -0.02f + rack * 0.02f; lh_z = 0.04f - rack * 0.07f; lh_ry = -26.0f; lh_rx = 8.0f; }
    }

    GunInspectPose ip;
    float insp_eff = (a->reload_t > 0.0f || a->swing_t > 0.0f || ads > 0.15f) ? 0.0f : a->inspect_t;
    gun_eval_inspect(id, insp_eff, &ip);
    lh_x += ip.lh_dx; lh_y += ip.lh_dy; lh_z += ip.lh_dz; lh_rx += ip.lh_drx; lh_ry += ip.lh_dry;

    float sc = (id == WEAP_C4) ? 0.62f : (id == WEAP_KNIFE ? 0.54f : (cat == WCAT_PISTOL ? 0.58f : (cat == WCAT_SNIPER ? 0.44f : 0.50f)));

    float hip_x = (id == WEAP_DUALIES) ? 0.0f : -0.185f, hip_y = -0.140f, hip_z = 0.355f;
    float ads_x = 0.0f, ads_y = -(0.010f + opt_y[id] * sc), ads_z = 0.205f;
    float px = hip_x + (ads_x - hip_x) * ads + bob_x + kick_x + rld_px + ip.px - a->sway_x * 0.22f;
    float py = hip_y + (ads_y - hip_y) * ads - bob_y + eq_y + kick_y + rld_py + ip.py - a->sway_y * 0.22f;
    float pz = hip_z + (ads_z - hip_z) * ads - kick_z + ip.pz;
    float rx = kick_rx + eq_rx + rld_rx + ip.rx;
    float ry = (8.0f * (1.0f - ads)) + rld_ry + ip.ry;
    float rz = kick_rz + eq_rz + rld_rz + ip.rz;

    // Knife firmly held inside clearly visible MC right hand; equip spins 3 FULL TURNS in-hand!
    float kt_x = 0, kt_y = 0, kt_z = 0, kt_rx = 0, kt_ry = 0, kt_rz = 0, kh_x = 0, kh_y = 0, kh_rx = 0;
    if (id == WEAP_KNIFE) {
        px = -0.175f + bob_x; py = -0.120f - bob_y; pz = 0.36f;
        rx = -4.0f; ry = 16.0f; rz = -10.0f - a->strafe_lean * 6.0f;
        kt_rx = -10.0f; kt_ry = 14.0f; kt_rz = -18.0f;
        if (a->equip_t > 0.0f && a->swing_t <= 0.0f) {
            // Non-linear snappy 1.0s 3-turn draw: in-hand palm spin (zero floating/detaching)
            float u = 1.0f - a->equip_t;
            float spin_u = 0.22f * u + 0.78f * (u * u * (3.0f - 2.0f * u));
            float lift = sinf(u * 3.14159f);
            float rise = (u < 0.15f) ? smooth(u / 0.15f) : 1.0f;
            float catch_dip = (u > 0.84f) ? sinf((u - 0.84f) / 0.16f * 3.14159f) * 0.020f : 0.0f;
            py -= (1.0f - rise) * 0.10f + catch_dip;
            kh_x = lift * 0.014f; kh_y = lift * 0.022f - catch_dip * 0.7f; kh_rx = -lift * 12.0f + catch_dip * 140.0f;
            kt_x = kh_x; kt_y = kh_y + lift * 0.008f;
            kt_rx = -10.0f + spin_u * 1080.0f;
            kt_ry = 14.0f + sinf(u * 6.28318f) * 16.0f;
            kt_rz = -18.0f + sinf(u * 9.42478f) * 12.0f;
        } else if (a->inspect_t > 0.0f && a->swing_t <= 0.0f) {
            float t = 1.0f - a->inspect_t;
            float env = (t < 0.16f) ? smooth(t / 0.16f) : (t > 0.84f ? 1.0f - smooth((t - 0.84f) / 0.16f) : 1.0f);
            kh_x = env * 0.042f; kh_y = env * 0.032f; kh_rx = -env * 8.0f;
            float fwd_spin = (t < 0.38f) ? smooth(t / 0.38f) : (t < 0.50f ? 1.0f : (t < 0.88f ? 1.0f - smooth((t - 0.50f) / 0.38f) : 0.0f));
            kt_x = kh_x; kt_y = kh_y + sinf(fwd_spin * 3.14159f) * 0.008f; kt_z = env * 0.006f;
            kt_rx = -10.0f + fwd_spin * 360.0f;
            kt_ry = 14.0f + sinf(t * 6.28318f) * 20.0f * env;
            kt_rz = -18.0f + fwd_spin * 180.0f;
        }
        if (a->swing_t > 0.0f) {
            float u = 1.0f - a->swing_t;
            float s = (u < 0.30f) ? smooth(u / 0.30f) : (1.0f - smooth((u - 0.30f) / 0.70f));
            if (a->swing_heavy) { pz += s * 0.20f; px += s * 0.10f; rx -= s * 32.0f; }
            else { px += s * 0.26f; py -= s * 0.05f; ry += s * 82.0f; rz -= s * 50.0f; }
        }
    } else if (id == WEAP_C4) {
        float tap = (a->plant_prog > 0.0f) ? sinf(a->plant_prog * 48.0f) * 0.015f : 0.0f;
        px = bob_x * 0.6f + ip.px; py = -0.13f - bob_y * 0.6f + eq_y + tap + ip.py; pz = 0.34f + ip.pz;
        rx = 16.0f + (a->plant_prog > 0.0f ? 14.0f : 0.0f) + ip.rx; ry = ip.ry; rz = -a->strafe_lean * 5.0f + ip.rz;
    }

    BeginMode3D(vm);
    rlPushMatrix();
    rlTranslatef(px, py, pz); rlRotatef(ry, 0, 1, 0); rlRotatef(rx, 1, 0, 0); rlRotatef(rz, 0, 0, 1);

    if (skin) {
        if (id == WEAP_C4 || id == WEAP_DUALIES) {
            rlPushMatrix(); rlTranslatef(-0.11f, -0.045f, -0.06f); rlRotatef(14, 0, 1, 0); rlRotatef(12, 1, 0, 0);
            mc_draw_fp_arm(skin, 0, 0.84f); rlPopMatrix();
            rlPushMatrix(); rlTranslatef(0.11f, -0.045f + (a->plant_prog > 0 ? sinf(a->plant_prog * 52.0f) * 0.03f : 0), -0.05f);
            rlRotatef(-16, 0, 1, 0); rlRotatef(12, 1, 0, 0); mc_draw_fp_arm(skin, 1, 0.84f); rlPopMatrix();
        } else {
            rlPushMatrix();
            if (id == WEAP_KNIFE) {
                rlTranslatef(-0.012f + kh_x, -0.042f + kh_y, -0.078f);
                rlRotatef(14.0f + kh_rx, 1, 0, 0); rlRotatef(4.0f, 0, 1, 0);
                mc_draw_fp_arm(skin, 0, 0.92f);
            } else if (cat == WCAT_PISTOL) {
                rlTranslatef(-0.018f - ads * 0.008f, -0.044f - ads * 0.010f + ip.rh_dy, -0.042f + ads * 0.005f);
                rlRotatef(14.0f + ip.rh_drx, 1, 0, 0); rlRotatef(10.0f, 0, 1, 0);
                mc_draw_fp_arm(skin, 0, 0.86f);
            } else {
                rlTranslatef(-0.022f - ads * 0.012f, -0.058f - ads * 0.018f + ip.rh_dy, -0.075f - ads * 0.012f);
                rlRotatef(14.0f + ip.rh_drx, 1, 0, 0); rlRotatef(10.0f, 0, 1, 0);
                mc_draw_fp_arm(skin, 0, 0.86f);
            }
            rlPopMatrix();
            if (cat >= WCAT_SMG || a->reload_t > 0.0f) {
                rlPushMatrix(); rlTranslatef(lh_x, lh_y, lh_z); rlRotatef(lh_ry, 0, 1, 0); rlRotatef(lh_rx, 1, 0, 0);
                mc_draw_fp_arm(skin, 1, 0.84f); rlPopMatrix();
            } else if (cat == WCAT_PISTOL && a->inspect_t <= 0.0f) {
                rlPushMatrix(); rlTranslatef(0.052f, -0.056f + ads * 0.010f, -0.022f + ads * 0.020f);
                rlRotatef(-32.0f, 0, 1, 0); rlRotatef(16.0f, 1, 0, 0);
                mc_draw_fp_arm(skin, 1, 0.82f); rlPopMatrix();
            }
        }
    }
    rlPushMatrix();
    rlTranslatef(kt_x, (id == WEAP_KNIFE ? -0.006f : 0.01f) + kt_y, (id == WEAP_C4) ? 0.04f : (id == WEAP_KNIFE ? 0.046f + kt_z : 0.06f));
    if (id == WEAP_KNIFE) { rlRotatef(kt_ry, 0, 1, 0); rlRotatef(kt_rx, 1, 0, 0); rlRotatef(kt_rz, 0, 0, 1); }
    else if (ip.gun_rx != 0.0f) rlRotatef(ip.gun_rx, 1, 0, 0);
    gun_draw_model(id, a, id == WEAP_KNIFE ? 0.76f : sc, WHITE);
    rlPopMatrix();
    rlPopMatrix();
    EndMode3D();
}
