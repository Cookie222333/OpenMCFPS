// Shared C99 Fluid & Rigid-Body Physics Engine (OpenMCFPS v9.1).
#include "physics.h"

#include <math.h>

static float pclamp(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

int phys_water_at(const VoxelCol *vc, float wx, float wy, float wz)
{
    if (!vc || !vc->loaded) return 0;
    float inv = 1.0f / vc->scale;
    int vx = (int)floorf((wx - vc->ox) * inv);
    int vy = (int)floorf((wy - vc->oy) * inv);
    int vz = (int)floorf((wz - vc->oz) * inv);
    if (!vcol_is_water_cell(vc, vx, vy, vz)) return 0;
    // Top surface of a water block sits at 0.88 of block height if air is above it.
    if (!vcol_is_water_cell(vc, vx, vy + 1, vz)) {
        float ly = (wy - vc->oy) * inv - (float)vy;
        if (ly > 0.88f) return 0;
    }
    return 1;
}

int phys_water_sample(const VoxelCol *vc, float x, float y, float z, float rad, float h,
                      float *out_submerge, int *out_head_sub)
{
    if (out_submerge) *out_submerge = 0.0f;
    if (out_head_sub) *out_head_sub = 0;
    if (!vc || !vc->loaded) return 0;
    int hits = 0;
    float offs[4][2] = { { -rad * 0.6f, -rad * 0.6f }, { rad * 0.6f, -rad * 0.6f },
                         { -rad * 0.6f,  rad * 0.6f }, { rad * 0.6f,  rad * 0.6f } };
    for (int s = 0; s < 4; s++) {
        float sy = y + h * (0.12f + 0.25f * (float)s);
        int layer = 0;
        for (int k = 0; k < 4; k++)
            if (phys_water_at(vc, x + offs[k][0], sy, z + offs[k][1])) { layer = 1; break; }
        if (layer) hits++;
    }
    if (out_submerge) *out_submerge = (float)hits * 0.25f;
    if (out_head_sub) *out_head_sub = phys_water_at(vc, x, y + h - 0.14f, z);
    return hits > 0;
}

int phys_step_water_player(PlayerSim *p, const InputCmd *in, const Map *m, float ph, float dt)
{
    if (!m->vcol) return 0;
    float sub = 0.0f; int head_sub = 0;
    if (!phys_water_sample(m->vcol, p->x, p->y, p->z, PLAYER_RADIUS, ph, &sub, &head_sub)) return 0;

    // MLG water cushion: entering water at high fall speed immediately damps downward impact!
    if (p->vy < -6.5f) p->vy *= 0.35f;

    float fwd = 0.0f, right = 0.0f;
    if (in->buttons & BTN_FWD)   fwd += 1.0f;
    if (in->buttons & BTN_BACK)  fwd -= 1.0f;
    if (in->buttons & BTN_RIGHT) right += 1.0f;
    if (in->buttons & BTN_LEFT)  right -= 1.0f;
    float len = sqrtf(fwd * fwd + right * right);
    if (len > 1.0f) { fwd /= len; right /= len; }

    float speed = MOVE_SPEED * weapon_def(p->weapon)->move_mult * (0.64f - 0.10f * sub);
    if (p->crouched) speed *= 0.72f;
    float fx = sinf(p->yaw), fz = cosf(p->yaw);
    float rx = -cosf(p->yaw), rz = sinf(p->yaw);
    float wish_vx = (fx * fwd + rx * right) * speed;
    float wish_vz = (fz * fwd + rz * right) * speed;

    // Fluid drag + smooth swim acceleration
    float drag = expf(-4.6f * dt);
    p->vx = p->vx * drag + (wish_vx - p->vx) * pclamp(7.5f * dt, 0.0f, 1.0f);
    p->vz = p->vz * drag + (wish_vz - p->vz) * pclamp(7.5f * dt, 0.0f, 1.0f);

    // Buoyancy vs reduced gravity + Space swim-up / Ctrl dive-down
    float net_g = GRAVITY * (0.20f - 0.14f * sub);
    p->vy -= net_g * dt;
    if (in->buttons & BTN_JUMP) {
        p->vy += (head_sub ? 15.5f : 12.0f) * dt;
        if (p->vy > 4.4f) p->vy = 4.4f;
    } else if (in->buttons & BTN_CROUCH) {
        p->vy -= 11.0f * dt;
        if (p->vy < -4.2f) p->vy = -4.2f;
    } else {
        p->vy *= expf(-3.8f * dt);
    }

    int hit_x = !vcol_step_horizontal(m->vcol, &p->x, &p->y, &p->z, p->vx * dt, 0.0f, PLAYER_RADIUS, ph, 0.55f);
    int hit_z = !vcol_step_horizontal(m->vcol, &p->x, &p->y, &p->z, 0.0f, p->vz * dt, PLAYER_RADIUS, ph, 0.55f);
    if (hit_x) p->vx = 0.0f;
    if (hit_z) p->vz = 0.0f;
    // MC-style water-edge hop: pushing against a shore wall while holding Space boosts cleanly onto land!
    if ((hit_x || hit_z) && (in->buttons & BTN_JUMP) && !head_sub && p->vy < 5.6f) p->vy = 6.2f;

    vcol_step_vertical(m->vcol, p->x, &p->y, p->z, &p->vy, &p->on_ground, PLAYER_RADIUS, ph, dt);
    float max_x = m->vcol->ox + m->vcol->sx * m->vcol->scale - PLAYER_RADIUS;
    float max_z = m->vcol->oz + m->vcol->sz * m->vcol->scale - PLAYER_RADIUS;
    p->x = pclamp(p->x, m->vcol->ox + PLAYER_RADIUS, max_x);
    p->z = pclamp(p->z, m->vcol->oz + PLAYER_RADIUS, max_z);
    if (p->y > 28.0f) { p->y = 28.0f; p->vy = 0.0f; }
    return 1;
}

int phys_step_nade_fluid(const VoxelCol *vc, float x, float y, float z,
                         float *vx, float *vy, float *vz, int is_molotov, float dt)
{
    if (!phys_water_at(vc, x, y + 0.10f, z)) return 0;
    if (is_molotov) return 2; // Water extinguishes Molotov immediately!
    float d = expf(-5.5f * dt);
    *vx *= d; *vz *= d;
    *vy = (*vy) * expf(-4.5f * dt) + 12.5f * dt; // buoyancy slows sink
    if (*vy > 1.8f) *vy = 1.8f;
    return 1;
}

void phys_apply_blast_impulse(PlayerSim *p, float bx, float by, float bz, float radius, float power)
{
    if (!p || !p->alive || radius <= 0.1f) return;
    float dx = p->x - bx, dy = (p->y + 0.9f) - by, dz = p->z - bz;
    float dist = sqrtf(dx * dx + dy * dy + dz * dz);
    if (dist >= radius || dist < 0.05f) return;
    float falloff = 1.0f - dist / radius;
    float imp = power * falloff;
    p->vx += (dx / dist) * imp;
    p->vz += (dz / dist) * imp;
    p->vy += pclamp((dy / dist) * imp * 0.65f + 3.4f * falloff, 1.5f, 8.5f);
    p->on_ground = 0;
}
