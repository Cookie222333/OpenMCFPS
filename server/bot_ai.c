#include "bot_ai.h"

#include <math.h>
#include <string.h>
#include "nav.h"
#include "nades.h"
#include "raycast.h"
#include "voxel_col.h"

typedef struct {
    NavPath  path;
    int      step;
    float    repath_cd, strafe_cd, strafe_dir;
    float    chk_x, chk_z, chk_t, unstick_t, unstick_dir;
    uint32_t rng;
} BotBrain;

static BotBrain brains[MAX_PLAYERS];
static uint32_t brng(BotBrain *b) { b->rng = b->rng * 1664525u + 1013904223u; return b->rng; }
static float brng_f(BotBrain *b)  { return (float)(brng(b) & 0xFFFFu) / 65535.0f; }

void bot_ai_reset(void)
{
    memset(brains, 0, sizeof brains);
    for (int i = 0; i < MAX_PLAYERS; i++) {
        brains[i].rng = 0x54321u + (uint32_t)i * 7919u;
        brains[i].strafe_dir = (i & 1) ? 1.0f : -1.0f;
        brains[i].unstick_dir = (i & 1) ? 1.0f : -1.0f;
    }
}

// Find a collision-free walkable point inside nav grid cell (gx, gz) near cur_y
static void cell_safe_point(const Map *m, int gx, int gz, float cur_y, float *ox, float *oy, float *oz)
{
    float cs = MAP_CS(m);
    float cx = ((float)gx + 0.5f) * cs, cz = ((float)gz + 0.5f) * cs;
    *ox = cx; *oz = cz; *oy = cur_y;
    if (!m->vcol) return;
    float o = cs * 0.28f;
    float off[5][2] = { {0,0}, {o,0}, {-o,0}, {0,o}, {0,-o} };
    for (int k = 0; k < 5; k++) {
        float ny = cur_y;
        if (vcol_walkable_step(m->vcol, cx + off[k][0], cz + off[k][1], cur_y, 1.25f, 0.34f, 1.78f, &ny)) {
            *ox = cx + off[k][0]; *oz = cz + off[k][1]; *oy = ny;
            return;
        }
    }
}

static void plan_path(const SrvState *s, int id, BotBrain *b)
{
    const SrvPlayer *me_p = &s->players[id];
    const PlayerSim *me = &me_p->sim;
    float cs = MAP_CS(&s->map);
    int sx = (int)floorf(me->x / cs), sz = (int)floorf(me->z / cs);
    int tx = sx, tz = sz;

    if (s->game_mode == MODE_DEFUSE) {
        if (s->bomb_state == BOMB_PLANTED && me_p->team == TEAM_CT) {
            tx = (int)floorf(s->bomb_x / cs); tz = (int)floorf(s->bomb_z / cs);
            if (nav_find_path(&s->map, sx, sz, me->y, tx, tz, &b->path)) { b->step = 0; b->repath_cd = 2.5f; return; }
        } else if (s->bomb_state == BOMB_DROPPED && me_p->team == TEAM_T) {
            tx = (int)floorf(s->bomb_x / cs); tz = (int)floorf(s->bomb_z / cs);
            if (nav_find_path(&s->map, sx, sz, me->y, tx, tz, &b->path)) { b->step = 0; b->repath_cd = 2.5f; return; }
        } else if (s->bomb_state == BOMB_CARRIED && s->bomb_carrier == id && s->map.sites[0].valid) {
            int site = (id & 1) && s->map.sites[1].valid ? 1 : 0;
            tx = (int)floorf(s->map.sites[site].x / cs); tz = (int)floorf(s->map.sites[site].z / cs);
            if (nav_find_path(&s->map, sx, sz, me->y, tx, tz, &b->path)) { b->step = 0; b->repath_cd = 4.0f; return; }
        }
    }

    if ((brng(b) % 10u) < 7u) {
        int cand[MAX_PLAYERS], cn = 0;
        for (int i = 0; i < MAX_PLAYERS; i++) {
            if (i == id || !s->players[i].used || !s->players[i].sim.alive) continue;
            if (s->game_mode != MODE_FFA && s->players[i].team == me_p->team) continue;
            cand[cn++] = i;
        }
        if (cn > 0) {
            int pick = cand[brng(b) % (uint32_t)cn];
            tx = (int)floorf(s->players[pick].sim.x / cs); tz = (int)floorf(s->players[pick].sim.z / cs);
            if (nav_find_path(&s->map, sx, sz, me->y, tx, tz, &b->path)) { b->step = 0; b->repath_cd = 3.5f; return; }
        }
    }
    // Fallback: route toward bomb sites or random reachable waypoint
    if (s->map.sites[0].valid && (brng(b) & 1u)) {
        int si = (s->map.sites[1].valid && (brng(b) & 2u)) ? 1 : 0;
        tx = (int)floorf(s->map.sites[si].x / cs); tz = (int)floorf(s->map.sites[si].z / cs);
        if (nav_find_path(&s->map, sx, sz, me->y, tx, tz, &b->path)) { b->step = 0; b->repath_cd = 4.0f; return; }
    }
    for (int tries = 0; tries < 24; tries++) {
        int gx = 1 + (int)(brng(b) % (uint32_t)(s->map.w > 2 ? s->map.w - 2 : 1));
        int gz = 1 + (int)(brng(b) % (uint32_t)(s->map.h > 2 ? s->map.h - 2 : 1));
        if (nav_find_path(&s->map, sx, sz, me->y, gx, gz, &b->path)) {
            b->step = 0; b->repath_cd = 4.0f + brng_f(b) * 2.5f; return;
        }
    }
}

static int find_visible_enemy(const SrvState *s, int id, float *out_dist)
{
    const SrvPlayer *me_p = &s->players[id];
    const PlayerSim *me = &me_p->sim;
    float ox = me->x, oy = me->y + sim_eye_h(me), oz = me->z;
    int best = -1; float best_d = 90.0f;
    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (i == id || !s->players[i].used || !s->players[i].sim.alive) continue;
        if (s->game_mode != MODE_FFA && s->players[i].team == me_p->team) continue;
        const PlayerSim *t = &s->players[i].sim;
        float dx = t->x - ox, dy = (t->y + 1.15f) - oy, dz = t->z - oz;
        float dist = sqrtf(dx * dx + dy * dy + dz * dz);
        if (dist < 0.2f || dist >= best_d) continue;
        if (raycast_map(&s->map, ox, oy, oz, dx / dist, dy / dist, dz / dist, dist) >= dist - 0.35f &&
            !nades_blocks_los(s, ox, oy, oz, t->x, t->y + 1.15f, t->z)) {
            best_d = dist; best = i;
        }
    }
    if (out_dist) *out_dist = best_d;
    return best;
}

void bot_ai_think(SrvState *s, int id, InputCmd *cmd)
{
    SrvPlayer *me_p = &s->players[id];
    PlayerSim *me = &me_p->sim;
    BotBrain *b = &brains[id];
    memset(cmd, 0, sizeof *cmd);
    cmd->dt = TICK_DT; cmd->render_tick = s->tick; cmd->want_weapon = 255; cmd->yaw = me->yaw;
    if (!me->alive || s->round_phase == RPHASE_FREEZE) return;

    if (s->game_mode == MODE_DEFUSE && s->round_phase == RPHASE_LIVE) {
        if (me_p->team == TEAM_T && s->bomb_state == BOMB_CARRIED && s->bomb_carrier == id) {
            if (map_in_bomb_site(&s->map, me->x, me->y, me->z) >= 0) { cmd->buttons |= BTN_USE; return; }
        }
        if (me_p->team == TEAM_CT && s->bomb_state == BOMB_PLANTED) {
            float dx = me->x - s->bomb_x, dz = me->z - s->bomb_z;
            if (dx * dx + dz * dz < 6.5f) { cmd->buttons |= BTN_USE; return; }
        }
    }

    b->repath_cd -= TICK_DT; b->strafe_cd -= TICK_DT; b->chk_t += TICK_DT;
    if (b->unstick_t > 0.0f) b->unstick_t -= TICK_DT;

    // Robust displacement-window stuck detector (checks every 0.45s so stairs/doorways never false-trigger)
    if (b->chk_t >= 0.45f) {
        float dx = me->x - b->chk_x, dz = me->z - b->chk_z;
        float dist2 = dx * dx + dz * dz;
        b->chk_x = me->x; b->chk_z = me->z; b->chk_t = 0.0f;
        if (dist2 < 0.14f) {
            b->unstick_t = 0.65f;
            b->unstick_dir = -b->unstick_dir;
            plan_path(s, id, b);
        }
    }
    if (b->repath_cd <= 0.0f || b->step >= b->path.count) plan_path(s, id, b);

    float enemy_dist = 0.0f;
    int target = find_visible_enemy(s, id, &enemy_dist);
    if (target >= 0) {
        const PlayerSim *e = &s->players[target].sim;
        float dx = e->x - me->x, dy = (e->y + 1.25f) - (me->y + sim_eye_h(me)), dz = e->z - me->z;
        float aim_yaw = atan2f(dx, dz), aim_pitch = atan2f(dy, sqrtf(dx * dx + dz * dz) + 0.01f);
        float t = (float)s->tick * TICK_DT + (float)id * 1.7f;
        aim_yaw += sinf(t * 2.5f) * 0.08f; aim_pitch += cosf(t * 2.0f) * 0.045f;

        float diff = proto_wrap_angle(aim_yaw - me->yaw);
        float max_turn = 5.2f * TICK_DT;
        if (diff > max_turn) diff = max_turn; if (diff < -max_turn) diff = -max_turn;
        cmd->yaw = proto_wrap_angle(me->yaw + diff); cmd->pitch = aim_pitch;

        if (me->weapon >= WEAP_GALIL && fabsf(diff) < 0.14f) {
            cmd->buttons |= BTN_CROUCH;
        } else {
            if (b->strafe_cd <= 0.0f) { b->strafe_dir = -b->strafe_dir; b->strafe_cd = 0.75f + brng_f(b); }
            cmd->buttons |= (b->strafe_dir > 0.0f) ? BTN_RIGHT : BTN_LEFT;
        }
        if (enemy_dist > 16.0f) cmd->buttons |= BTN_FWD;
        if (weapon_def(me->weapon)->can_scope && enemy_dist > 12.0f) cmd->buttons |= BTN_ALTFIRE;
        if (fabsf(diff) < 0.22f && ((s->tick + (uint32_t)id) % 2 == 0 || weapon_def(me->weapon)->mode == FMODE_AUTO))
            cmd->buttons |= BTN_FIRE;
        if (me->ammo[me->weapon] == 0) cmd->buttons |= BTN_RELOAD;
        return;
    }

    if (b->step < b->path.count) {
        float cs = MAP_CS(&s->map), reach2 = (cs * 0.65f) * (cs * 0.65f);
        float wx = 0, wy = me->y, wz = 0;
        cell_safe_point(&s->map, b->path.gx[b->step], b->path.gz[b->step], me->y, &wx, &wy, &wz);
        float d2 = (wx - me->x) * (wx - me->x) + (wz - me->z) * (wz - me->z);
        if (d2 < reach2 && b->step + 1 < b->path.count) {
            b->step++;
            cell_safe_point(&s->map, b->path.gx[b->step], b->path.gz[b->step], me->y, &wx, &wy, &wz);
        } else if (b->step + 1 < b->path.count) {
            float nx, ny, nz;
            cell_safe_point(&s->map, b->path.gx[b->step + 1], b->path.gz[b->step + 1], me->y, &nx, &ny, &nz);
            float nd2 = (nx - me->x) * (nx - me->x) + (nz - me->z) * (nz - me->z);
            if (nd2 < d2) { b->step++; wx = nx; wy = ny; wz = nz; }
        }

        float goal_yaw = atan2f(wx - me->x, wz - me->z);
        float diff = proto_wrap_angle(goal_yaw - me->yaw);
        float max_turn = 7.5f * TICK_DT;
        if (diff > max_turn) diff = max_turn; if (diff < -max_turn) diff = -max_turn;
        cmd->yaw = proto_wrap_angle(me->yaw + diff);
        cmd->buttons |= BTN_FWD;

        // Auto-jump ledges/stairs & whisker-steer around doorway corners on 3D voxel maps!
        if (s->map.vcol) {
            float fx = sinf(cmd->yaw), fz = cosf(cmd->yaw), rx = -cosf(cmd->yaw), rz = sinf(cmd->yaw);
            float px = me->x + fx * 0.95f, pz = me->z + fz * 0.95f;
            int low_blk = vcol_aabb_solid(s->map.vcol, px - 0.30f, me->y + 0.15f, pz - 0.30f, px + 0.30f, me->y + 1.10f, pz + 0.30f);
            int hi_blk  = vcol_aabb_solid(s->map.vcol, px - 0.30f, me->y + 1.20f, pz - 0.30f, px + 0.30f, me->y + 2.35f, pz + 0.30f);
            if (wy > me->y + 0.35f || (low_blk && !hi_blk)) {
                cmd->buttons |= BTN_JUMP;
            } else if (low_blk && hi_blk) {
                float lx = me->x + (fx - rx * 0.85f) * 1.0f, lz = me->z + (fz - rz * 0.85f) * 1.0f;
                float rrx = me->x + (fx + rx * 0.85f) * 1.0f, rrz = me->z + (fz + rz * 0.85f) * 1.0f;
                int l_blk = vcol_aabb_solid(s->map.vcol, lx - 0.30f, me->y + 0.25f, lz - 0.30f, lx + 0.30f, me->y + 1.70f, lz + 0.30f);
                int r_blk = vcol_aabb_solid(s->map.vcol, rrx - 0.30f, me->y + 0.25f, rrz - 0.30f, rrx + 0.30f, me->y + 1.70f, rrz + 0.30f);
                if (!l_blk && r_blk) cmd->buttons |= BTN_LEFT;
                else if (l_blk && !r_blk) cmd->buttons |= BTN_RIGHT;
                else cmd->buttons |= (b->unstick_dir > 0.0f) ? BTN_RIGHT : BTN_LEFT;
            }
        }
        if (b->unstick_t > 0.0f) {
            cmd->buttons |= (b->unstick_dir > 0.0f) ? BTN_RIGHT : BTN_LEFT;
            if (b->unstick_t > 0.35f) cmd->buttons |= BTN_JUMP;
        }
        if (me->ammo[me->weapon] < weapon_def(me->weapon)->mag_size / 2) cmd->buttons |= BTN_RELOAD;
    }
}
