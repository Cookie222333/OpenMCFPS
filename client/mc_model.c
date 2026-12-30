#include "mc_model.h"

#include <math.h>
#include "gun_models.h"
#include "rlgl.h"
#include "weapons.h"

static void uv_quad(Vector3 p0, Vector3 p1, Vector3 p2, Vector3 p3,
                    float u0, float v0, float u1, float v1, Color c)
{
    rlColor4ub(c.r, c.g, c.b, c.a);
    rlTexCoord2f(u0, v0); rlVertex3f(p0.x, p0.y, p0.z);
    rlTexCoord2f(u0, v1); rlVertex3f(p1.x, p1.y, p1.z);
    rlTexCoord2f(u1, v1); rlVertex3f(p2.x, p2.y, p2.z);
    rlTexCoord2f(u1, v0); rlVertex3f(p3.x, p3.y, p3.z);
}

static Color sh_col(Color base, float f)
{
    return (Color){ (unsigned char)(base.r * f), (unsigned char)(base.g * f),
                    (unsigned char)(base.b * f), base.a };
}

// Draw a full MC box or upper/lower segment with vertical stretch `pad_top/pad_bot` to overlap joints cleanly (ZERO air gaps!).
static void draw_mc_seg_pad(Texture2D tex, float tw, float th, int u, int v, int bw, int bh, int bd,
                            int seg, float ox, float oy, float oz, float scale,
                            float pad_top, float pad_bot, Color tint)
{
    int sh = (seg == 0) ? bh : (bh / 2);
    int v_side = (seg == 2) ? (v + bd + bh / 2) : (v + bd);
    float hx = bw * 0.5f * scale, hy = sh * 0.5f * scale, hz = bd * 0.5f * scale;
    float x0 = ox - hx, x1 = ox + hx, z0 = oz - hz, z1 = oz + hz;
    float y0 = oy - hy - pad_bot, y1 = oy + hy + pad_top;

    float fu = 1.0f / tw, fv = 1.0f / th;
    rlSetTexture(tex.id);
    rlBegin(RL_QUADS);
    uv_quad((Vector3){x0,y1,z1},(Vector3){x0,y0,z1},(Vector3){x1,y0,z1},(Vector3){x1,y1,z1},
            (u+bd+bw)*fu, v_side*fv, (u+bd)*fu, (v_side+sh)*fv, sh_col(tint, 0.98f));
    uv_quad((Vector3){x1,y1,z0},(Vector3){x1,y0,z0},(Vector3){x0,y0,z0},(Vector3){x0,y1,z0},
            (u+2*bd+2*bw)*fu, v_side*fv, (u+2*bd+bw)*fu, (v_side+sh)*fv, sh_col(tint, 0.80f));
    uv_quad((Vector3){x1,y1,z1},(Vector3){x1,y0,z1},(Vector3){x1,y0,z0},(Vector3){x1,y1,z0},
            (u+2*bd+bw)*fu, v_side*fv, (u+bd+bw)*fu, (v_side+sh)*fv, sh_col(tint, 0.88f));
    uv_quad((Vector3){x0,y1,z0},(Vector3){x0,y0,z0},(Vector3){x0,y0,z1},(Vector3){x0,y1,z1},
            (u+bd)*fu, v_side*fv, u*fu, (v_side+sh)*fv, sh_col(tint, 0.84f));
    uv_quad((Vector3){x0,y1,z0},(Vector3){x0,y1,z1},(Vector3){x1,y1,z1},(Vector3){x1,y1,z0},
            (u+bd+bw)*fu, v*fv, (u+bd)*fu, (v+bd)*fv, sh_col(tint, 1.00f));
    uv_quad((Vector3){x0,y0,z1},(Vector3){x0,y0,z0},(Vector3){x1,y0,z0},(Vector3){x1,y0,z1},
            (u+bd+2*bw)*fu, v*fv, (u+bd+bw)*fu, (v+bd)*fv, sh_col(tint, 0.68f));
    rlEnd();
    rlSetTexture(0);
}

static void draw_mc_seg(Texture2D tex, float tw, float th, int u, int v, int bw, int bh, int bd,
                        int seg, float ox, float oy, float oz, float scale, Color tint)
{
    draw_mc_seg_pad(tex, tw, th, u, v, bw, bh, bd, seg, ox, oy, oz, scale, 0.0f, 0.0f, tint);
}

// Seamless 2-segment articulated limb with overlapping socket caps at shoulder/hip AND elbow/knee (ZERO air gaps even at 90 deg bend!)
static void draw_limb_2seg(const McSkin *sk, int modern, int u, int v, int ou, int ov,
                           int bw, float U, float upper_rx, float upper_ry, float upper_rz,
                           float joint_rx, float joint_rz, Color tint, int attach_gun, int weap_id)
{
    float tw = (float)sk->skin.width, th = (float)sk->skin.height;
    float ov_cap = 1.05f * U;
    rlPushMatrix();
    rlRotatef(upper_ry, 0, 1, 0);
    rlRotatef(upper_rx, 1, 0, 0);
    rlRotatef(upper_rz, 0, 0, 1);
    draw_mc_seg_pad(sk->skin, tw, th, u, v, bw, 12, 4, 1, 0, -3.0f*U, 0, U, ov_cap, ov_cap, tint);
    if (modern) draw_mc_seg_pad(sk->skin, tw, th, ou, ov, bw, 12, 4, 1, 0, -3.0f*U, 0, U * 1.07f, ov_cap * 0.6f, ov_cap * 0.6f, tint);

    // Joint pivot at elbow / knee (-6*U) with overlapping rounded-feel plug core!
    rlTranslatef(0, -6.0f*U, 0);
    rlRotatef(joint_rx * 0.5f, 1, 0, 0);
    draw_mc_seg_pad(sk->skin, tw, th, u, v, bw, 12, 4, 1, 0, 0.0f, 0, U * 0.99f, -1.6f*U, -1.6f*U, tint);
    rlRotatef(joint_rx * 0.5f, 1, 0, 0);
    rlRotatef(joint_rz, 0, 0, 1);

    draw_mc_seg_pad(sk->skin, tw, th, u, v, bw, 12, 4, 2, 0, -3.0f*U, 0, U, ov_cap, 0.0f, tint);
    if (modern) draw_mc_seg_pad(sk->skin, tw, th, ou, ov, bw, 12, 4, 2, 0, -3.0f*U, 0, U * 1.07f, ov_cap * 0.5f, 0.0f, tint);

    if (attach_gun) {
        GunAnimState ga = { 0 };
        rlPushMatrix();
        if (weap_id == WEAP_KNIFE) {
            rlTranslatef(0, -5.0f*U, 2.2f*U);
            rlRotatef(76.0f, 1, 0, 0);
            rlRotatef(-18.0f, 0, 0, 1);
            gun_draw_model(weap_id, &ga, 0.88f, tint);
        } else {
            rlTranslatef(0, -5.2f*U, 2.0f*U);
            rlRotatef(84.0f, 1, 0, 0);
            gun_draw_model(weap_id, &ga, 0.86f, tint);
        }
        rlPopMatrix();
    }
    rlPopMatrix();
}

void mc_draw_player(const McSkin *skin, Vector3 pos, float yaw_rad, const McAnim *a)
{
    if (!skin || skin->skin.id == 0) return;
    const float U = 0.05625f;
    float tw = (float)skin->skin.width, th = (float)skin->skin.height;
    int modern = (skin->skin.height >= 64);
    int arm_w = skin->is_slim ? 3 : 4;
    Color tint = a->hurt ? (Color){ 255, 130, 130, 255 } : WHITE;

    float spd = a->speed01, ph = a->walk_phase, breath = sinf(a->idle_t * 2.4f), sq = a->land_squish;
    // Upgraded expressive Mo' Bends dynamics: springy hip bounce, hip roll, tactical 14° shooter stance, fluid arm/knee synergy!
    float run_bob = fabsf(sinf(ph)) * 0.118f * spd;
    float hip_roll = sinf(ph) * 6.5f * spd;
    float crouch_drop = (a->crouched ? -0.27f : 0.0f) - sq * 0.24f;
    float pitch_deg = a->aim_pitch * 57.29578f;

    float torso_lean  = (a->crouched ? 28.0f : (spd * 22.5f)) + sq * 25.0f + breath * 2.2f;
    float torso_roll  = a->strafe_lean * 18.5f - hip_roll * 0.55f;
    float torso_twist = sinf(ph) * 14.5f * spd + (a->show_gun ? 14.0f : 0.0f);
    float hip_y = 11.6f * U + crouch_drop + run_bob;

    rlPushMatrix();
    rlTranslatef(pos.x, pos.y, pos.z);
    rlRotatef(yaw_rad * 57.29578f, 0, 1, 0);

    // Solid pelvis bridge cube (blends waist angle & adds subtle lateral sway!)
    rlPushMatrix();
    rlTranslatef(sinf(ph) * 0.022f * spd, hip_y, 0);
    rlRotatef(torso_lean * 0.45f, 1, 0, 0);
    rlRotatef(torso_roll * 0.50f + hip_roll, 0, 0, 1);
    draw_mc_seg_pad(skin->skin, tw, th, 16, 16, 8, 12, 4, 2, 0, 0.0f, 0, U * 0.985f, -1.6f*U, -1.4f*U, tint);
    rlPopMatrix();

    // === UPPER BODY HIERARCHY (pelvis -> torso -> head, cape, arms) ===
    rlPushMatrix();
    rlTranslatef(0, hip_y, 0);
    rlRotatef(torso_twist, 0, 1, 0);
    rlRotatef(torso_lean, 1, 0, 0);
    rlRotatef(torso_roll, 0, 0, 1);

    // Torso extended slightly downward (-1.2*U) to seal completely into pelvis at all lean angles!
    draw_mc_seg_pad(skin->skin, tw, th, 16, 16, 8, 12, 4, 0, 0, 6*U + breath*0.005f, 0, U, 0.4f*U, 1.35f*U, tint);
    if (modern) draw_mc_seg_pad(skin->skin, tw, th, 16, 32, 8, 12, 4, 0, 0, 6*U + breath*0.005f, 0, U * 1.06f, 0.2f*U, 0.8f*U, tint);

    if (a->team == 0 || a->team == 1) {
        Color bc = (a->team == 0) ? (Color){ 235, 76, 66, 255 } : (Color){ 68, 168, 248, 255 };
        DrawCube((Vector3){ 0, 9*U,  2.35f*U }, 5.6f*U, 1.8f*U, 0.45f*U, bc);
        DrawCube((Vector3){ 0, 9*U, -2.35f*U }, 5.6f*U, 1.8f*U, 0.45f*U, bc);
    }
    if (a->show_cape && skin->has_cape && skin->cape.id > 0) {
        float cape_ang = 12.0f + spd * 44.0f + (a->airborne ? 22.0f : 0.0f) + sinf(a->idle_t * 3.8f + ph * 0.5f) * 6.0f;
        rlPushMatrix();
        rlTranslatef(0, 11.8f*U, -2.15f*U);
        rlRotatef(cape_ang, 1, 0, 0); rlRotatef(180.0f, 0, 1, 0);
        draw_mc_seg(skin->cape, (float)skin->cape.width, (float)skin->cape.height, 0, 0, 10, 16, 1, 0, 0, -8*U, 0.55f*U, U, tint);
        rlPopMatrix();
    }
    if (a->has_bomb && a->weapon_id != WEAP_C4) {
        DrawCube((Vector3){ 0, 4.0f*U, -4.6f*U }, 5.0f*U, 4.4f*U, 2.2f*U, (Color){ 204, 48, 42, 255 });
        DrawCube((Vector3){ 0, 4.0f*U, -4.7f*U }, 5.2f*U, 1.3f*U, 2.3f*U, (Color){ 242, 242, 242, 255 });
    }

    // Head tucked neatly into neck/shoulder line (-0.75*U overlap -> zero floating neck gap!)
    rlPushMatrix();
    rlTranslatef(0, 11.35f*U + breath * 0.006f, 0);
    rlRotatef(-torso_twist * 0.7f + a->head_yaw_deg, 0, 1, 0);
    rlRotatef(-torso_lean * 0.65f - pitch_deg * 0.60f, 1, 0, 0);
    rlRotatef(-torso_roll * 0.55f, 0, 0, 1);
    draw_mc_seg(skin->skin, tw, th, 0, 0, 8, 8, 8, 0, 0, 4*U, 0, U, tint);
    if (skin->has_hat) draw_mc_seg(skin->skin, tw, th, 32, 0, 8, 8, 8, 0, 0, 4*U, 0, U * 1.11f, tint);
    rlPopMatrix();

    // Seamless shoulder sockets tucked 0.55*U inward into torso sides!
    float arm_ox = -(3.45f + arm_w * 0.5f) * U;
    int two_hand = a->show_gun && (weapon_category(a->weapon_id) >= WCAT_SMG);
    float rld_dip = sinf(a->reload_t * 3.14159f);

    WeapCat wcat = weapon_category(a->weapon_id);
    float r_base = (wcat == WCAT_PISTOL) ? -72.0f : (wcat == WCAT_SNIPER ? -56.0f : (wcat == WCAT_MELEE ? -44.0f : -62.0f));
    float r_ux = a->show_gun ? (r_base - pitch_deg * 0.78f - torso_lean * 0.48f - rld_dip * 28.0f + breath * 2.4f)
                             : (sinf(ph) * 60.0f * spd - 8.0f + breath * 2.0f);
    float r_ex = a->show_gun ? ((wcat == WCAT_PISTOL ? -18.0f : -40.0f) + breath * 3.4f) : (-24.0f - fabsf(sinf(ph)) * 38.0f * spd);
    rlPushMatrix();
    rlTranslatef(arm_ox, 10.6f*U + fabsf(sinf(ph)) * 0.008f * spd, 0);
    draw_limb_2seg(skin, modern, 40, 16, 40, 32, arm_w, U, r_ux, a->show_gun ? (wcat == WCAT_MELEE ? 24.0f : 14.0f) : 0.0f, 4.0f,
                   r_ex, 0.0f, tint, a->show_gun, a->weapon_id);
    rlPopMatrix();

    float l_ux = two_hand ? ((wcat == WCAT_SNIPER ? -52.0f : -58.0f) - pitch_deg * 0.72f - torso_lean * 0.46f + rld_dip * 44.0f + breath * 2.0f)
                          : (a->show_gun ? (-42.0f + rld_dip * 34.0f + breath * 2.0f) : (-sinf(ph) * 60.0f * spd - 8.0f - breath * 2.0f));
    float l_uy = two_hand ? -44.0f : (a->show_gun ? -24.0f : 0.0f);
    float l_ex = two_hand ? (-46.0f + rld_dip * 34.0f) : (-24.0f - fabsf(cosf(ph)) * 36.0f * spd);
    rlPushMatrix();
    rlTranslatef(-arm_ox, 10.6f*U, 0);
    draw_limb_2seg(skin, modern, modern ? 32 : 40, modern ? 48 : 16, 48, 48, arm_w, U,
                   l_ux, l_uy, -4.0f, l_ex, 0.0f, tint, 0, 0);
    rlPopMatrix();
    rlPopMatrix();

    // === ARTICULATED LEGS WITH SEAMLESS HIP SOCKETS & EXAGGERATED KNEE FLEX ===
    float r_hip, r_knee, l_hip, l_knee;
    if (a->airborne) {
        r_hip = -42.0f; r_knee = 66.0f;
        l_hip =  22.0f; l_knee = 46.0f;
    } else if (a->crouched) {
        float csw = sinf(ph) * 24.0f * spd;
        r_hip = -52.0f + csw; r_knee = 74.0f;
        l_hip = -30.0f - csw; l_knee = 58.0f;
    } else {
        float rs = sinf(ph) * spd, ls = -rs;
        float r_lag = sinf(ph - 0.68f) * spd, l_lag = -r_lag;
        r_hip = -rs * 54.0f - sq * 32.0f;
        l_hip = -ls * 54.0f - sq * 32.0f;
        r_knee = (r_lag > 0.0f ? r_lag * 64.0f : -r_lag * 16.0f) + 10.0f + sq * 52.0f;
        l_knee = (l_lag > 0.0f ? l_lag * 64.0f : -l_lag * 16.0f) + 10.0f + sq * 52.0f;
    }

    rlPushMatrix();
    rlTranslatef(-1.95f*U, hip_y + 0.5f*U, 0);
    draw_limb_2seg(skin, modern, 0, 16, 0, 32, 4, U, r_hip, 0, 0, r_knee, 0, tint, 0, 0);
    rlPopMatrix();
    rlPushMatrix();
    rlTranslatef(1.95f*U, hip_y + 0.5f*U, 0);
    draw_limb_2seg(skin, modern, modern ? 16 : 0, modern ? 48 : 16, 0, 48, 4, U, l_hip, 0, 0, l_knee, 0, tint, 0, 0);
    rlPopMatrix();

    rlPopMatrix();
}

void mc_draw_fp_arm(const McSkin *skin, int is_left, float scale)
{
    if (!skin || skin->skin.id == 0) return;
    int arm_w = skin->is_slim ? 3 : 4;
    float tw = (float)skin->skin.width, th = (float)skin->skin.height;
    int modern = (skin->skin.height >= 64);
    float s = 0.025f * scale;
    int u  = (is_left && modern) ? 32 : 40;
    int v  = (is_left && modern) ? 48 : 16;
    int ou = (is_left && modern) ? 48 : 40;
    int ov = (is_left && modern) ? 48 : 32;

    rlPushMatrix();
    rlRotatef(-90.0f, 1, 0, 0);
    draw_mc_seg(skin->skin, tw, th, u, v, arm_w, 12, 4, 0, 0, 0, 0, s, WHITE);
    if (modern) draw_mc_seg(skin->skin, tw, th, ou, ov, arm_w, 12, 4, 0, 0, 0, 0, s * 1.08f, WHITE);
    rlPopMatrix();
}
