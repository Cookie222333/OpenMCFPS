#include "nades.h"

#include <math.h>
#include <string.h>
#include "physics.h"
#include "raycast.h"

void nades_reset(SrvState *s) { memset(s->nades, 0, sizeof s->nades); }

void nades_throw(SrvState *s, int id, uint8_t nade_type, float yaw, float pitch)
{
    if (nade_type > NADE_MOLOTOV || s->round_phase == RPHASE_FREEZE) return;
    SrvPlayer *p = &s->players[id];
    if (!p->used || !p->sim.alive) return;
    if (s->game_mode == MODE_DEFUSE && p->nades[nade_type] == 0) return;

    int slot = -1;
    for (int i = 0; i < MAX_NADES; i++) if (!s->nades[i].active) { slot = i; break; }
    if (slot < 0) return;

    p->spawn_prot_t = 0.0f;
    if (s->game_mode == MODE_DEFUSE) p->nades[nade_type]--;
    float cp = cosf(pitch);
    float fx = sinf(yaw) * cp, fy = sinf(pitch), fz = cosf(yaw) * cp;
    SrvNade *n = &s->nades[slot];
    n->active = 1; n->type = nade_type; n->state = NSTATE_FLY; n->owner_id = id;
    n->x = p->sim.x + fx * 0.45f;
    n->y = p->sim.y + sim_eye_h(&p->sim) - 0.12f;
    n->z = p->sim.z + fz * 0.45f;
    n->vx = fx * 17.0f + p->sim.vx * 0.35f;
    n->vy = fy * 17.0f + 3.6f;
    n->vz = fz * 17.0f + p->sim.vz * 0.35f;
    n->timer = (nade_type == NADE_FLASH) ? 1.35f : (nade_type == NADE_HE ? 1.65f : (nade_type == NADE_MOLOTOV ? 2.1f : 1.55f));
}

int nades_blocks_los(const SrvState *s, float ax, float ay, float az, float bx, float by, float bz)
{
    float dx = bx - ax, dy = by - ay, dz = bz - az;
    float len2 = dx * dx + dy * dy + dz * dz;
    if (len2 < 0.01f) return 0;
    for (int i = 0; i < MAX_NADES; i++) {
        const SrvNade *n = &s->nades[i];
        if (!n->active || n->state != NSTATE_SMOKE) continue;
        float cx = n->x, cy = n->y + 1.4f, cz = n->z;
        float t = ((cx - ax) * dx + (cy - ay) * dy + (cz - az) * dz) / len2;
        if (t < 0.0f) t = 0.0f; if (t > 1.0f) t = 1.0f;
        float px = ax + dx * t - cx, py = ay + dy * t - cy, pz = az + dz * t - cz;
        if (px * px + py * py + pz * pz <= 4.1f * 4.1f) return 1;
    }
    return 0;
}

static void detonate_he(SrvState *s, const SrvNade *n)
{
    for (int i = 0; i < MAX_PLAYERS; i++) {
        SrvPlayer *v = &s->players[i];
        if (!v->used || !v->sim.alive) continue;
        float ex = v->sim.x, ey = v->sim.y + 0.95f, ez = v->sim.z;
        float dx = ex - n->x, dy = ey - n->y, dz = ez - n->z;
        float dist = sqrtf(dx * dx + dy * dy + dz * dz);
        if (dist > 7.6f || dist < 0.01f) continue;
        // Real wall LOS occlusion: HE won't unfairly blast through thick sandstone walls!
        float hit = raycast_map(&s->map, n->x, n->y + 0.15f, n->z, dx / dist, dy / dist, dz / dist, dist);
        if (hit < dist - 0.55f) continue;
        int dmg = (int)(98.0f * (1.0f - dist / 7.6f));
        if (dmg > 0) combat_apply_damage(s, n->owner_id, i, dmg, WEAP_AK47, HIT_STOMACH);
        phys_apply_blast_impulse(&v->sim, n->x, n->y, n->z, 7.6f, 9.5f);
    }
}

static void detonate_flash(SrvState *s, const SrvNade *n)
{
    for (int i = 0; i < MAX_PLAYERS; i++) {
        SrvPlayer *v = &s->players[i];
        if (!v->used || !v->sim.alive) continue;
        float ex = v->sim.x, ey = v->sim.y + sim_eye_h(&v->sim), ez = v->sim.z;
        float dx = n->x - ex, dy = n->y - ey, dz = n->z - ez;
        float dist = sqrtf(dx * dx + dy * dy + dz * dz);
        if (dist > 25.0f || dist < 0.05f) continue;
        float hit = raycast_map(&s->map, ex, ey, ez, dx / dist, dy / dist, dz / dist, dist);
        if (hit < dist - 0.45f) continue;
        float cp = cosf(v->sim.pitch);
        float fx = sinf(v->sim.yaw) * cp, fy = sinf(v->sim.pitch), fz = cosf(v->sim.yaw) * cp;
        float dot = (dx * fx + dy * fy + dz * fz) / dist;
        float dur = (dot > 0.35f) ? 3.2f : (dot > -0.1f ? 1.4f : 0.38f);
        dur *= (1.0f - dist / 28.0f);
        if (dur > v->flash_t) v->flash_t = dur;
    }
}

static float fire_tick_acc = 0.0f;

void nades_tick(SrvState *s)
{
    fire_tick_acc += TICK_DT;
    int do_burn = 0;
    if (fire_tick_acc >= 0.25f) { fire_tick_acc -= 0.25f; do_burn = 1; }

    for (int i = 0; i < MAX_PLAYERS; i++)
        if (s->players[i].used && s->players[i].flash_t > 0.0f)
            if ((s->players[i].flash_t -= TICK_DT) < 0.0f) s->players[i].flash_t = 0.0f;

    for (int i = 0; i < MAX_NADES; i++) {
        SrvNade *n = &s->nades[i];
        if (!n->active) continue;
        n->timer -= TICK_DT;

        if (n->state == NSTATE_SMOKE) { if (n->timer <= 0.0f) n->active = 0; continue; }
        if (n->state == NSTATE_FIRE) {
            if (phys_water_at(s->map.vcol, n->x, n->y + 0.12f, n->z)) { n->active = 0; continue; }
            if (do_burn) {
                for (int p = 0; p < MAX_PLAYERS; p++) {
                    SrvPlayer *v = &s->players[p];
                    if (!v->used || !v->sim.alive) continue;
                    float dx = v->sim.x - n->x, dz = v->sim.z - n->z;
                    if (dx * dx + dz * dz <= 3.6f * 3.6f && fabsf(v->sim.y - n->y) < 1.8f)
                        combat_apply_damage(s, n->owner_id, p, 10, WEAP_AK47, HIT_LEG);
                }
            }
            if (n->timer <= 0.0f) n->active = 0;
            continue;
        }

        n->vy -= 18.0f * TICK_DT;
        int wf = phys_step_nade_fluid(s->map.vcol, n->x, n->y, n->z, &n->vx, &n->vy, &n->vz,
                                      n->type == NADE_MOLOTOV, TICK_DT);
        if (wf == 2) { n->active = 0; continue; } // Water extinguished Molotov!
        float nx = n->x + n->vx * TICK_DT;
        int hit_x = s->map.vcol ? vcol_aabb_solid(s->map.vcol, nx - 0.12f, n->y, n->z - 0.12f, nx + 0.12f, n->y + 0.24f, n->z + 0.12f)
                                : (map_low_h(&s->map, (int)floorf(nx / MAP_CELL_SIZE), (int)floorf(n->z / MAP_CELL_SIZE)) > n->y + 0.1f);
        if (hit_x) n->vx *= -0.48f; else n->x = nx;
        float nz = n->z + n->vz * TICK_DT;
        int hit_z = s->map.vcol ? vcol_aabb_solid(s->map.vcol, n->x - 0.12f, n->y, nz - 0.12f, n->x + 0.12f, n->y + 0.24f, nz + 0.12f)
                                : (map_low_h(&s->map, (int)floorf(n->x / MAP_CELL_SIZE), (int)floorf(nz / MAP_CELL_SIZE)) > n->y + 0.1f);
        if (hit_z) n->vz *= -0.48f; else n->z = nz;
        float ny = n->y + n->vy * TICK_DT;
        if (s->map.vcol) {
            if (vcol_aabb_solid(s->map.vcol, n->x - 0.12f, ny, n->z - 0.12f, n->x + 0.12f, ny + 0.24f, n->z + 0.12f)) {
                if (n->vy < 0.0f && n->type == NADE_MOLOTOV) {
                    n->state = NSTATE_FIRE; n->vx = n->vy = n->vz = 0.0f; n->timer = 7.0f; continue;
                }
                n->vy = -n->vy * 0.42f; n->vx *= 0.68f; n->vz *= 0.68f;
            } else n->y = ny;
        } else {
            n->y = ny;
            float fl = map_low_h(&s->map, (int)floorf(n->x / MAP_CELL_SIZE), (int)floorf(n->z / MAP_CELL_SIZE));
            if (n->y < fl + 0.12f) {
                n->y = fl + 0.12f;
                if (n->type == NADE_MOLOTOV) { n->state = NSTATE_FIRE; n->vx = n->vy = n->vz = 0.0f; n->timer = 7.0f; continue; }
                n->vy = -n->vy * 0.42f; n->vx *= 0.68f; n->vz *= 0.68f;
            }
        }
        if (n->timer <= 0.0f) {
            if (n->type == NADE_HE) { detonate_he(s, n); n->active = 0; }
            else if (n->type == NADE_FLASH) { detonate_flash(s, n); n->active = 0; }
            else if (n->type == NADE_MOLOTOV) { n->state = NSTATE_FIRE; n->vx = n->vy = n->vz = 0.0f; n->timer = 7.0f; }
            else { n->state = NSTATE_SMOKE; n->vx = n->vy = n->vz = 0.0f; n->timer = 15.0f; }
        }
    }
}
