#include "gun_inspect.h"

#include <math.h>
#include <string.h>
#include "weapons.h"

static float clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
static float sm(float t)      { t = clamp01(t); return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f); } // C2 quintic silk easing!
static float bell(float t, float a, float b)
{
    if (t <= a || t >= b) return 0.0f;
    return sinf((t - a) / (b - a) * 3.14159265f);
}

// Note on VM camera (+Z forward, +Y up, +X LEFT):
// Positive ry rotates barrel smoothly LEFT across center screen (NEVER jerks hands off to the right!).
void gun_eval_inspect(int weapon_id, float inspect_t, GunInspectPose *out)
{
    memset(out, 0, sizeof *out);
    if (inspect_t <= 0.001f || weapon_id == WEAP_KNIFE) return;

    float t = clamp01(1.0f - inspect_t);
    WeapCat cat = weapon_category(weapon_id);
    float env = (t < 0.20f) ? sm(t / 0.20f) : (t > 0.80f ? 1.0f - sm((t - 0.80f) / 0.20f) : 1.0f);

    if (weapon_id == WEAP_C4) {
        out->py = env * 0.048f; out->pz = env * 0.020f;
        out->rx = -14.0f * env;
        out->ry = sinf(t * 6.283185f) * 32.0f * env;
        out->rz = sinf(t * 3.141592f) * 12.0f;
        return;
    }

    if (cat == WCAT_PISTOL) {
        // Side presentation -> clean 360 spin -> chamber press-check -> crisp settle
        float spin = (t > 0.22f && t < 0.56f) ? sm((t - 0.22f) / 0.34f) : 0.0f;
        float chk  = bell(t, 0.62f, 0.80f);
        out->px = env * 0.062f;
        out->py = env * 0.042f + chk * 0.012f;
        out->pz = env * 0.040f;
        out->rx = -7.0f * env - chk * 5.0f;
        out->ry = 34.0f * env;
        out->rz = (t < 0.55f ? -18.0f : 22.0f) * env * (t < 0.55f ? 1.0f : sm((t - 0.55f) / 0.15f));
        out->gun_rx = (t > 0.22f && t < 0.56f && weapon_id != WEAP_DUALIES) ? (spin * 360.0f) : 0.0f;
        out->bolt_z = -chk * 0.052f;
        out->rh_dy = -bell(t, 0.22f, 0.54f) * 0.014f;
        return;
    }

    if (cat == WCAT_SNIPER) {
        // Broadside optic admire -> tilt roll -> smooth bolt partial-open chamber check -> lock shut
        float roll_flip = (t < 0.42f) ? -1.0f : (t < 0.60f ? -1.0f + 2.0f * sm((t - 0.42f) / 0.18f) : 1.0f);
        float bolt_chk = bell(t, 0.54f, 0.78f);
        out->px = env * 0.078f;
        out->py = env * 0.042f + bolt_chk * 0.010f;
        out->pz = env * 0.032f;
        out->rx = -8.0f * env + sinf(t * 6.283185f) * 3.5f * env;
        out->ry = 42.0f * env;
        out->rz = roll_flip * 20.0f * env;
        out->bolt_z = -bolt_chk * 0.088f;
        out->lh_dy = -env * 0.012f + bolt_chk * 0.024f;
        out->lh_dz = -bolt_chk * 0.042f;
        return;
    }

    // Rifles / SMGs / Shotguns / LMGs: left sweep -> drop mag showcase & slap back -> flip & bolt chamber check
    float roll_flip = (t < 0.46f) ? -1.0f : (t < 0.62f ? -1.0f + 2.0f * sm((t - 0.46f) / 0.16f) : 1.0f);
    float mag_drop = (t > 0.20f && t < 0.48f) ? (t < 0.30f ? sm((t - 0.20f) / 0.10f) : (t < 0.38f ? 1.0f : 1.0f - sm((t - 0.38f) / 0.10f))) : 0.0f;
    float bolt_chk = bell(t, 0.64f, 0.80f);

    out->px = env * 0.082f;
    out->py = env * 0.044f + mag_drop * 0.018f;
    out->pz = env * 0.036f;
    out->rx = -9.0f * env + sinf(t * 6.283185f) * 3.0f * env - mag_drop * 6.0f;
    out->ry = 46.0f * env;
    out->rz = roll_flip * 22.0f * env;
    out->mag_y = -mag_drop * 0.145f;
    out->bolt_z = -bolt_chk * 0.072f;

    out->lh_dy = -env * 0.014f - mag_drop * 0.076f + bolt_chk * 0.022f;
    out->lh_dz = -mag_drop * 0.012f - bolt_chk * 0.036f;
    out->lh_drx = mag_drop * 16.0f;
}
