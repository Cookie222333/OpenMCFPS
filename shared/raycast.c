#include "raycast.h"

#include <math.h>
#include "sim.h"

static int ray_aabb(float ox, float oy, float oz, float dx, float dy, float dz,
                    float minx, float miny, float minz,
                    float maxx, float maxy, float maxz, float max_t, float *out_t)
{
    float tmin = 0.0f, tmax = max_t;
    float o[3] = { ox, oy, oz }, d[3] = { dx, dy, dz };
    float b0[3] = { minx, miny, minz }, b1[3] = { maxx, maxy, maxz };
    for (int i = 0; i < 3; i++) {
        if (fabsf(d[i]) < 1e-7f) { if (o[i] < b0[i] || o[i] > b1[i]) return 0; }
        else {
            float inv = 1.0f / d[i];
            float t1 = (b0[i] - o[i]) * inv, t2 = (b1[i] - o[i]) * inv;
            if (t1 > t2) { float tmp = t1; t1 = t2; t2 = tmp; }
            if (t1 > tmin) tmin = t1;
            if (t2 < tmax) tmax = t2;
            if (tmin > tmax) return 0;
        }
    }
    *out_t = tmin;
    return 1;
}

float raycast_map(const Map *m, float ox, float oy, float oz,
                  float dx, float dy, float dz, float max_dist)
{
    if (m->vcol) return vcol_raycast(m->vcol, ox, oy, oz, dx, dy, dz, max_dist);
    float best = max_dist;
    if (dy < -1e-6f && oy > 0.0f) {
        float tf = -oy / dy;
        if (tf >= 0.0f && tf < best) best = tf;
    }
    int gx = (int)floorf(ox / MAP_CELL_SIZE), gz = (int)floorf(oz / MAP_CELL_SIZE);
    int step_x = dx >= 0.0f ? 1 : -1, step_z = dz >= 0.0f ? 1 : -1;
    float inv_dx = fabsf(dx) > 1e-6f ? fabsf(MAP_CELL_SIZE / dx) : 1e30f;
    float inv_dz = fabsf(dz) > 1e-6f ? fabsf(MAP_CELL_SIZE / dz) : 1e30f;
    float next_x = (dx >= 0.0f ? (float)(gx + 1) * MAP_CELL_SIZE - ox : ox - (float)gx * MAP_CELL_SIZE);
    float next_z = (dz >= 0.0f ? (float)(gz + 1) * MAP_CELL_SIZE - oz : oz - (float)gz * MAP_CELL_SIZE);
    float t_max_x = fabsf(dx) > 1e-6f ? next_x / fabsf(dx) : 1e30f;
    float t_max_z = fabsf(dz) > 1e-6f ? next_z / fabsf(dz) : 1e30f;

    for (int iter = 0; iter < 160; iter++) {
        MapCell c = map_cell(m, gx, gz);
        float bx = (float)gx * MAP_CELL_SIZE, bz = (float)gz * MAP_CELL_SIZE;
        float low = (float)c.low_dm * 0.1f;
        float cbot = (float)c.ceil_bot_dm * 0.1f, ctop = (float)c.ceil_top_dm * 0.1f;
        float hit_t;
        int hit = 0;
        if (low > 0.0f && ray_aabb(ox, oy, oz, dx, dy, dz,
                                   bx, 0.0f, bz, bx + MAP_CELL_SIZE, low, bz + MAP_CELL_SIZE, best, &hit_t)) {
            best = hit_t; hit = 1;
        }
        if (ctop > cbot && ray_aabb(ox, oy, oz, dx, dy, dz,
                                    bx, cbot, bz, bx + MAP_CELL_SIZE, ctop, bz + MAP_CELL_SIZE, best, &hit_t)) {
            best = hit_t; hit = 1;
        }
        if (hit) break;
        if (t_max_x < t_max_z) { if (t_max_x > best) break; gx += step_x; t_max_x += inv_dx; }
        else { if (t_max_z > best) break; gz += step_z; t_max_z += inv_dz; }
        if (gx < -1 || gz < -1 || gx > m->w || gz > m->h) break;
    }
    return best;
}

float raycast_player(float ox, float oy, float oz, float dx, float dy, float dz,
                     float px, float py, float pz, int crouched, float max_dist, int *out_zone)
{
    // Exact Minecraft-proportion 4-zone hitboxes (Head / Chest / Stomach / Leg)
    float s = crouched ? 0.76f : 1.0f;
    float best = max_dist;
    int zone = HIT_NONE;
    float t;
    if (ray_aabb(ox, oy, oz, dx, dy, dz, px - 0.25f, py + 1.38f * s, pz - 0.25f, px + 0.25f, py + 1.84f * s, pz + 0.25f, best, &t)) {
        best = t; zone = HIT_HEAD;
    }
    if (ray_aabb(ox, oy, oz, dx, dy, dz, px - 0.36f, py + 0.96f * s, pz - 0.26f, px + 0.36f, py + 1.38f * s, pz + 0.26f, best, &t)) {
        best = t; zone = HIT_CHEST;
    }
    if (ray_aabb(ox, oy, oz, dx, dy, dz, px - 0.30f, py + 0.64f * s, pz - 0.22f, px + 0.30f, py + 0.96f * s, pz + 0.22f, best, &t)) {
        best = t; zone = HIT_STOMACH;
    }
    if (ray_aabb(ox, oy, oz, dx, dy, dz, px - 0.28f, py + 0.00f,     pz - 0.22f, px + 0.28f, py + 0.64f * s, pz + 0.22f, best, &t)) {
        best = t; zone = HIT_LEG;
    }
    if (zone == HIT_NONE) return -1.0f;
    if (out_zone) *out_zone = zone;
    return best;
}
