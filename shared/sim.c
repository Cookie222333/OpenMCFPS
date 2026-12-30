#include "sim.h"
#include "physics.h"

#include <math.h>
#include <string.h>

static float clamp_f(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

float sim_eye_h(const PlayerSim *p) { return p->crouched ? PLAYER_CROUCH_EYE : PLAYER_EYE_HEIGHT; }

void sim_spawn(PlayerSim *p, const SpawnPoint *sp, uint8_t primary, uint8_t secondary)
{
    memset(p, 0, sizeof *p);
    p->x = sp->x; p->y = sp->y; p->z = sp->z;
    p->yaw = proto_wrap_angle(sp->yaw);
    p->alive = 1;
    p->hp = PLAYER_MAX_HP;
    p->primary_weap = weapon_is_primary(primary) ? primary : 255;
    p->secondary_weap = weapon_is_secondary(secondary) ? secondary : WEAP_GLOCK;
    p->weapon = (p->primary_weap < WEAP_COUNT) ? p->primary_weap : p->secondary_weap;
    for (int i = 0; i < WEAP_COUNT; i++) {
        const WeaponDef *w = weapon_def(i);
        p->ammo[i] = w->mag_size;
        p->reserve[i] = w->max_reserve;
    }
}

static int footprint_ok(const Map *m, float x, float y, float z, float h, float step_allow, float *out_floor)
{
    int x0 = (int)floorf((x - PLAYER_RADIUS) / MAP_CELL_SIZE);
    int x1 = (int)floorf((x + PLAYER_RADIUS) / MAP_CELL_SIZE);
    int z0 = (int)floorf((z - PLAYER_RADIUS) / MAP_CELL_SIZE);
    int z1 = (int)floorf((z + PLAYER_RADIUS) / MAP_CELL_SIZE);
    float floor_h = 0.0f;

    for (int gz = z0; gz <= z1; gz++) {
        for (int gx = x0; gx <= x1; gx++) {
            MapCell c = map_cell(m, gx, gz);
            float low = (float)c.low_dm * 0.1f;
            float cbot = (float)c.ceil_bot_dm * 0.1f, ctop = (float)c.ceil_top_dm * 0.1f;
            if (low > y + step_allow) return 0;
            if (low > floor_h) floor_h = low;
            if (ctop > cbot) {
                if (y + step_allow >= ctop) {
                    if (ctop > floor_h) floor_h = ctop;
                } else {
                    float base = low > y ? low : y;
                    if (base + h > cbot - 0.02f) return 0;
                }
            }
        }
    }
    if (out_floor) *out_floor = floor_h;
    return 1;
}

static void move_axis(PlayerSim *p, const Map *m, float dx, float dz, float ph)
{
    float nx = p->x + dx, nz = p->z + dz;
    float step = p->on_ground ? STEP_HEIGHT : 0.14f;
    float floor_h = 0.0f;
    if (footprint_ok(m, nx, p->y, nz, ph, step, &floor_h)) {
        p->x = nx; p->z = nz;
        if (floor_h > p->y && floor_h <= p->y + step) {
            p->y = floor_h;
            if (p->vy < 0.0f) p->vy = 0.0f;
            p->on_ground = 1;
        }
        return;
    }
    if (dx != 0.0f) p->vx = 0.0f;
    if (dz != 0.0f) p->vz = 0.0f;
}

void sim_step_move(PlayerSim *p, const InputCmd *in, const Map *m)
{
    if (!p->alive) return;
    float dt = clamp_f(in->dt, 0.001f, 0.1f);
    p->yaw = proto_wrap_angle(in->yaw);
    p->pitch = clamp_f(in->pitch, -1.48f, 1.48f);

    p->crouched = (in->buttons & BTN_CROUCH) != 0;
    float ph = p->crouched ? PLAYER_CROUCH_H : PLAYER_HEIGHT;

    // Shared Fluid Physics Engine: real water buoyancy, swimming, edge-hop & MLG fall cushion!
    if (phys_step_water_player(p, in, m, ph, dt)) return;

    float fwd = 0.0f, right = 0.0f;
    if (in->buttons & BTN_FWD)   fwd += 1.0f;
    if (in->buttons & BTN_BACK)  fwd -= 1.0f;
    if (in->buttons & BTN_RIGHT) right += 1.0f;
    if (in->buttons & BTN_LEFT)  right -= 1.0f;
    float len = sqrtf(fwd * fwd + right * right);
    if (len > 1.0f) { fwd /= len; right /= len; }

    float speed = MOVE_SPEED * weapon_def(p->weapon)->move_mult;
    if (p->crouched) speed *= 0.42f;
    else if (in->buttons & BTN_WALK) speed *= 0.52f;
    if (p->scoped) speed *= 0.62f;

    float fx = sinf(p->yaw), fz = cosf(p->yaw);
    float rx = -cosf(p->yaw), rz = sinf(p->yaw);
    float wish_vx = (fx * fwd + rx * right) * speed;
    float wish_vz = (fz * fwd + rz * right) * speed;

    // CS-style snappy counter-strafe: opposite direction input gives 2.6x brake accel!
    float accel;
    if (!p->on_ground) {
        accel = 4.2f;
    } else if (len < 0.01f) {
        accel = 17.0f; // crisp stop friction
    } else {
        float dot = wish_vx * p->vx + wish_vz * p->vz;
        accel = (dot < -0.5f) ? 42.0f : 16.0f; // instant snap when counter-strafing!
    }
    float blend = clamp_f(accel * dt, 0.0f, 1.0f);
    p->vx += (wish_vx - p->vx) * blend;
    p->vz += (wish_vz - p->vz) * blend;
    if (p->on_ground && len < 0.01f && (p->vx * p->vx + p->vz * p->vz) < 0.04f) {
        p->vx = p->vz = 0.0f;
    }

    if (p->on_ground && (in->buttons & BTN_JUMP)) {
        p->vy = JUMP_VEL;
        p->on_ground = 0;
    }
    if (m->vcol) {
        float step = p->on_ground ? STEP_HEIGHT : 0.18f;
        p->vy -= GRAVITY * dt;
        if (!vcol_step_horizontal(m->vcol, &p->x, &p->y, &p->z, p->vx * dt, 0.0f, PLAYER_RADIUS, ph, step)) p->vx = 0.0f;
        if (!vcol_step_horizontal(m->vcol, &p->x, &p->y, &p->z, 0.0f, p->vz * dt, PLAYER_RADIUS, ph, step)) p->vz = 0.0f;
        vcol_step_vertical(m->vcol, p->x, &p->y, p->z, &p->vy, &p->on_ground, PLAYER_RADIUS, ph, dt);
        float max_x = m->vcol->ox + m->vcol->sx * m->vcol->scale - PLAYER_RADIUS;
        float max_z = m->vcol->oz + m->vcol->sz * m->vcol->scale - PLAYER_RADIUS;
        p->x = clamp_f(p->x, m->vcol->ox + PLAYER_RADIUS, max_x);
        p->z = clamp_f(p->z, m->vcol->oz + PLAYER_RADIUS, max_z);
        if (p->y > 28.0f) { p->y = 28.0f; p->vy = 0.0f; }
        return;
    }

    float prev_y = p->y;
    int was_ground = p->on_ground;
    p->vy -= GRAVITY * dt;
    move_axis(p, m, p->vx * dt, 0.0f, ph);
    move_axis(p, m, 0.0f, p->vz * dt, ph);

    float step_snap = was_ground ? STEP_HEIGHT : 0.16f;
    float drop_base = (p->y > prev_y ? p->y : prev_y);
    p->y += p->vy * dt;
    float floor_h = 0.0f, ceil_h = 1e9f;
    int x0 = (int)floorf((p->x - PLAYER_RADIUS) / MAP_CELL_SIZE);
    int x1 = (int)floorf((p->x + PLAYER_RADIUS) / MAP_CELL_SIZE);
    int z0 = (int)floorf((p->z - PLAYER_RADIUS) / MAP_CELL_SIZE);
    int z1 = (int)floorf((p->z + PLAYER_RADIUS) / MAP_CELL_SIZE);
    for (int gz = z0; gz <= z1; gz++) {
        for (int gx = x0; gx <= x1; gx++) {
            MapCell c = map_cell(m, gx, gz);
            float low = (float)c.low_dm * 0.1f;
            float cbot = (float)c.ceil_bot_dm * 0.1f, ctop = (float)c.ceil_top_dm * 0.1f;
            // Smooth slab/stair/bed support: never sink into 0.5m half-slabs or stacked 1m blocks!
            if (low <= drop_base + step_snap && low > floor_h) floor_h = low;
            if (ctop > cbot) {
                if (ctop <= drop_base + step_snap && ctop > floor_h) floor_h = ctop;
                else if (drop_base + ph <= cbot + 0.08f && cbot < ceil_h) ceil_h = cbot;
            }
        }
    }
    if (p->y + ph > ceil_h) { p->y = ceil_h - ph; if (p->vy > 0.0f) p->vy = 0.0f; }
    if (p->y <= floor_h + 0.02f) { p->y = floor_h; p->vy = 0.0f; p->on_ground = 1; }
    else p->on_ground = 0;

    float cs = MAP_CS(m);
    float max_x = m->w * cs - PLAYER_RADIUS;
    float max_z = m->h * cs - PLAYER_RADIUS;
    p->x = clamp_f(p->x, PLAYER_RADIUS, max_x);
    p->z = clamp_f(p->z, PLAYER_RADIUS, max_z);
    if (p->y > 26.0f) { p->y = 26.0f; p->vy = 0.0f; }
}
