#include "voxel_col.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VCOL_CACHE_MAX 4
static VoxelCol vcache[VCOL_CACHE_MAX];

static inline uint16_t vc_get(const VoxelCol *vc, int vx, int vy, int vz)
{
    if (vx < 0 || vy < 0 || vz < 0 || vx >= vc->sx || vy >= vc->sy || vz >= vc->sz) return 0;
    return vc->data[(vy * vc->sz + vz) * vc->sx + vx];
}

const VoxelCol *vcol_load(const char *map_code)
{
    if (!map_code || !map_code[0]) return NULL;
    for (int i = 0; i < VCOL_CACHE_MAX; i++)
        if (vcache[i].loaded && !strcmp(vcache[i].code, map_code)) return &vcache[i];

    int slot = -1;
    for (int i = 0; i < VCOL_CACHE_MAX; i++) if (!vcache[i].loaded) { slot = i; break; }
    if (slot < 0) slot = VCOL_CACHE_MAX - 1;
    VoxelCol *vc = &vcache[slot];
    if (vc->data) { free(vc->data); vc->data = NULL; }
    memset(vc, 0, sizeof *vc);

    const char *pf[3] = { "assets/maps/", "../assets/maps/", "../../assets/maps/" };
    char path[160]; FILE *fp = NULL;
    for (int i = 0; i < 3 && !fp; i++) { snprintf(path, sizeof path, "%s%s.omcv", pf[i], map_code); fp = fopen(path, "rb"); }
    if (!fp) return NULL;

    char magic[4]; uint16_t sx, sy, sz; float ox, oy, oz, sc; uint32_t rle_n;
    if (fread(magic, 1, 4, fp) != 4 || (memcmp(magic, "OMCV", 4) != 0 && memcmp(magic, "OMC3", 4) != 0) ||
        fread(&sx, 2, 1, fp) != 1 || fread(&sy, 2, 1, fp) != 1 || fread(&sz, 2, 1, fp) != 1 ||
        fread(&ox, 4, 1, fp) != 1 || fread(&oy, 4, 1, fp) != 1 || fread(&oz, 4, 1, fp) != 1 ||
        fread(&sc, 4, 1, fp) != 1) { fclose(fp); return NULL; }
    vc->water_mat[VMAT_CORE_WATER] = 1;
    int is_v3 = (magic[3] == '3');
    if (is_v3) {
        uint16_t pal_n = 0;
        if (fread(&pal_n, 2, 1, fp) != 1) { fclose(fp); return NULL; }
        for (uint16_t i = 0; i < pal_n; i++) {
            uint8_t len = 0; char bname[64];
            if (fread(&len, 1, 1, fp) != 1) { fclose(fp); return NULL; }
            uint8_t rlen = len < 63 ? len : 63;
            if (rlen > 0 && fread(bname, 1, rlen, fp) != rlen) { fclose(fp); return NULL; }
            if (len > rlen) fseek(fp, (long)(len - rlen), SEEK_CUR);
            bname[rlen] = '\0';
            if (i + 1 < 2048 && strstr(bname, "water") != NULL) vc->water_mat[i + 1] = 1;
        }
    }
    if (fread(&rle_n, 4, 1, fp) != 1) { fclose(fp); return NULL; }
    size_t total = (size_t)sx * (size_t)sy * (size_t)sz;
    if (total == 0 || total > 192u * 64u * 192u) { fclose(fp); return NULL; }

    vc->data = (uint16_t *)calloc(total, sizeof(uint16_t));
    if (!vc->data) { fclose(fp); return NULL; }
    size_t pos = 0;
    for (uint32_t i = 0; i < rle_n && pos < total; i++) {
        uint16_t run = 0, cell = 0; uint8_t bid = 0;
        if (fread(&run, 2, 1, fp) != 1) break;
        if (is_v3) { if (fread(&cell, 2, 1, fp) != 1) break; }
        else { if (fread(&bid, 1, 1, fp) != 1) break; cell = VCELL_FROM_V2(bid); }
        if (pos + run > total) run = (uint16_t)(total - pos);
        if (VCELL_MAT(cell) > 0) for (uint16_t k = 0; k < run; k++) vc->data[pos + k] = cell;
        pos += run;
    }
    fclose(fp);
    vc->sx = sx; vc->sy = sy; vc->sz = sz;
    vc->ox = ox; vc->oy = oy; vc->oz = oz; vc->scale = sc > 0.1f ? sc : 1.0f;
    snprintf(vc->code, sizeof vc->code, "%s", map_code);
    vc->loaded = 1;
    return vc;
}

int vcol_is_water_cell(const VoxelCol *vc, int vx, int vy, int vz)
{
    uint16_t m = VCELL_MAT(vc_get(vc, vx, vy, vz));
    return (m > 0 && m < 2048 && vc->water_mat[m]) ? 1 : 0;
}

int vcol_cell_box(const VoxelCol *vc, int vx, int vy, int vz, float b[6])
{
    uint16_t c = vc_get(vc, vx, vy, vz);
    uint16_t m = VCELL_MAT(c);
    if (m == 0 || (m < 2048 && vc->water_mat[m])) return 0;
    uint8_t sh = VCELL_SHAPE(c);
    if (sh == VSHAPE_DECOR) return 0;
    float s = vc->scale;
    float x0 = vc->ox + (float)vx * s, y0 = vc->oy + (float)vy * s, z0 = vc->oz + (float)vz * s;
    float x1 = x0 + s, y1 = y0 + s, z1 = z0 + s;
    if (sh == VSHAPE_SLAB_B || (sh >= VSHAPE_STAIR_N && sh <= VSHAPE_STAIR_W)) { y1 = y0 + s * 0.50f; }
    else if (sh == VSHAPE_SLAB_T) { y0 = y0 + s * 0.50f; }
    else if (sh == VSHAPE_THIN) { y1 = y0 + s * 0.12f; }
    else if (sh == VSHAPE_FENCE) { x0 += s * 0.30f; x1 -= s * 0.30f; z0 += s * 0.30f; z1 -= s * 0.30f; }
    b[0] = x0; b[1] = y0; b[2] = z0; b[3] = x1; b[4] = y1; b[5] = z1;
    return 1;
}

static inline int box_overlap(float ax0, float ay0, float az0, float ax1, float ay1, float az1, const float b[6])
{
    return (ax0 < b[3] - 1e-4f && ax1 > b[0] + 1e-4f &&
            ay0 < b[4] - 1e-4f && ay1 > b[1] + 1e-4f &&
            az0 < b[5] - 1e-4f && az1 > b[2] + 1e-4f);
}

int vcol_aabb_solid(const VoxelCol *vc, float x0, float y0, float z0, float x1, float y1, float z1)
{
    float inv = 1.0f / vc->scale;
    int vx0 = (int)floorf((x0 - vc->ox) * inv), vx1 = (int)floorf((x1 - vc->ox) * inv);
    int vy0 = (int)floorf((y0 - vc->oy) * inv), vy1 = (int)floorf((y1 - vc->oy) * inv);
    int vz0 = (int)floorf((z0 - vc->oz) * inv), vz1 = (int)floorf((z1 - vc->oz) * inv);
    if (vx0 < 0 || vz0 < 0 || vx1 >= vc->sx || vz1 >= vc->sz) return 1;
    if (vy0 < 0) vy0 = 0;
    if (vy1 >= vc->sy) vy1 = vc->sy - 1;
    for (int vy = vy0; vy <= vy1; vy++)
        for (int vz = vz0; vz <= vz1; vz++)
            for (int vx = vx0; vx <= vx1; vx++) {
                float b[6];
                if (vcol_cell_box(vc, vx, vy, vz, b) && box_overlap(x0, y0, z0, x1, y1, z1, b)) return 1;
            }
    return 0;
}

int vcol_step_horizontal(const VoxelCol *vc, float *x, float *y, float *z,
                         float dx, float dz, float rad, float h, float step_allow)
{
    float nx = *x + dx, nz = *z + dz;
    if (!vcol_aabb_solid(vc, nx - rad, *y + 0.02f, nz - rad, nx + rad, *y + h - 0.02f, nz + rad)) {
        *x = nx; *z = nz; return 1;
    }
    if (step_allow <= 0.01f) return 0;

    // Find the highest colliding box top within [y, y + step_allow] and try stepping smoothly onto it!
    float inv = 1.0f / vc->scale;
    int vx0 = (int)floorf((nx - rad - vc->ox) * inv), vx1 = (int)floorf((nx + rad - vc->ox) * inv);
    int vz0 = (int)floorf((nz - rad - vc->oz) * inv), vz1 = (int)floorf((nz + rad - vc->oz) * inv);
    int vy0 = (int)floorf((*y - vc->oy) * inv), vy1 = (int)floorf((*y + step_allow + 0.05f - vc->oy) * inv);
    if (vx0 < 0 || vz0 < 0 || vx1 >= vc->sx || vz1 >= vc->sz) return 0;
    if (vy0 < 0) vy0 = 0;
    if (vy1 >= vc->sy) vy1 = vc->sy - 1;

    float best_top = *y;
    for (int vy = vy0; vy <= vy1; vy++)
        for (int vz = vz0; vz <= vz1; vz++)
            for (int vx = vx0; vx <= vx1; vx++) {
                float b[6];
                if (!vcol_cell_box(vc, vx, vy, vz, b)) continue;
                if (nx - rad < b[3] - 1e-4f && nx + rad > b[0] + 1e-4f &&
                    nz - rad < b[5] - 1e-4f && nz + rad > b[2] + 1e-4f &&
                    b[4] > best_top && b[4] <= *y + step_allow + 0.02f) {
                    best_top = b[4];
                }
            }
    if (best_top > *y + 0.005f &&
        !vcol_aabb_solid(vc, nx - rad, best_top + 0.02f, nz - rad, nx + rad, best_top + h - 0.02f, nz + rad)) {
        *x = nx; *z = nz; *y = best_top;
        return 1;
    }
    return 0;
}

void vcol_step_vertical(const VoxelCol *vc, float x, float *y, float z,
                        float *vy, uint8_t *on_ground, float rad, float h, float dt)
{
    float old_y = *y, new_y = old_y + (*vy) * dt;
    float inv = 1.0f / vc->scale;
    int vx0 = (int)floorf((x - rad - vc->ox) * inv), vx1 = (int)floorf((x + rad - vc->ox) * inv);
    int vz0 = (int)floorf((z - rad - vc->oz) * inv), vz1 = (int)floorf((z + rad - vc->oz) * inv);
    if (vx0 < 0) vx0 = 0; if (vz0 < 0) vz0 = 0;
    if (vx1 >= vc->sx) vx1 = vc->sx - 1; if (vz1 >= vc->sz) vz1 = vc->sz - 1;

    float min_y = (new_y < old_y ? new_y : old_y) - 0.10f;
    float max_y = (new_y > old_y ? new_y : old_y) + h + 0.10f;
    int vy0 = (int)floorf((min_y - vc->oy) * inv), vy1 = (int)floorf((max_y - vc->oy) * inv);
    if (vy0 < 0) vy0 = 0; if (vy1 >= vc->sy) vy1 = vc->sy - 1;

    float best_floor = vc->oy, best_ceil = 1e9f;
    for (int j = vy0; j <= vy1; j++)
        for (int vz = vz0; vz <= vz1; vz++)
            for (int vx = vx0; vx <= vx1; vx++) {
                float b[6];
                if (!vcol_cell_box(vc, vx, j, vz, b)) continue;
                if (!(x - rad < b[3] - 1e-4f && x + rad > b[0] + 1e-4f &&
                      z - rad < b[5] - 1e-4f && z + rad > b[2] + 1e-4f)) continue;
                if (b[4] <= old_y + 0.08f && b[4] > best_floor) best_floor = b[4];
                if (b[1] >= old_y + h - 0.08f && b[1] < best_ceil) best_ceil = b[1];
            }

    if (*vy > 0.0f && new_y + h > best_ceil) { new_y = best_ceil - h; *vy = 0.0f; }
    if (new_y <= best_floor + 0.015f) { *y = best_floor; *vy = 0.0f; *on_ground = 1; }
    else { *y = new_y; *on_ground = 0; }
}

static int ray_box_hit(float ox, float oy, float oz, float dx, float dy, float dz, const float b[6], float max_t, float *out_t)
{
    float tmin = 0.0f, tmax = max_t;
    float o[3] = { ox, oy, oz }, d[3] = { dx, dy, dz };
    for (int i = 0; i < 3; i++) {
        if (fabsf(d[i]) < 1e-7f) { if (o[i] < b[i] || o[i] > b[i + 3]) return 0; }
        else {
            float inv = 1.0f / d[i];
            float t1 = (b[i] - o[i]) * inv, t2 = (b[i + 3] - o[i]) * inv;
            if (t1 > t2) { float tmp = t1; t1 = t2; t2 = tmp; }
            if (t1 > tmin) tmin = t1;
            if (t2 < tmax) tmax = t2;
            if (tmin > tmax) return 0;
        }
    }
    *out_t = tmin;
    return 1;
}

float vcol_raycast(const VoxelCol *vc, float ox, float oy, float oz,
                   float dx, float dy, float dz, float max_dist)
{
    float s = vc->scale, inv = 1.0f / s;
    float rx = (ox - vc->ox) * inv, ry = (oy - vc->oy) * inv, rz = (oz - vc->oz) * inv;
    int vx = (int)floorf(rx), vy = (int)floorf(ry), vz = (int)floorf(rz);
    int sx = dx >= 0.0f ? 1 : -1, sy = dy >= 0.0f ? 1 : -1, sz = dz >= 0.0f ? 1 : -1;
    float tx_d = fabsf(dx) > 1e-6f ? fabsf(s / dx) : 1e30f;
    float ty_d = fabsf(dy) > 1e-6f ? fabsf(s / dy) : 1e30f;
    float tz_d = fabsf(dz) > 1e-6f ? fabsf(s / dz) : 1e30f;
    float tx_m = fabsf(dx) > 1e-6f ? ((dx >= 0.0f ? (float)(vx + 1) - rx : rx - (float)vx) * s / fabsf(dx)) : 1e30f;
    float ty_m = fabsf(dy) > 1e-6f ? ((dy >= 0.0f ? (float)(vy + 1) - ry : ry - (float)vy) * s / fabsf(dy)) : 1e30f;
    float tz_m = fabsf(dz) > 1e-6f ? ((dz >= 0.0f ? (float)(vz + 1) - rz : rz - (float)vz) * s / fabsf(dz)) : 1e30f;

    float best = max_dist;
    for (int iter = 0; iter < 320; iter++) {
        if (vx >= 0 && vy >= 0 && vz >= 0 && vx < vc->sx && vy < vc->sy && vz < vc->sz) {
            float b[6], ht;
            if (vcol_cell_box(vc, vx, vy, vz, b) && ray_box_hit(ox, oy, oz, dx, dy, dz, b, best, &ht)) return ht;
        }
        float t_next = tx_m < ty_m ? (tx_m < tz_m ? tx_m : tz_m) : (ty_m < tz_m ? ty_m : tz_m);
        if (t_next > best) break;
        if (tx_m <= ty_m && tx_m <= tz_m) { vx += sx; tx_m += tx_d; }
        else if (ty_m <= tz_m) { vy += sy; ty_m += ty_d; }
        else { vz += sz; tz_m += tz_d; }
        if (vx < -2 || vz < -2 || vx > vc->sx + 1 || vz > vc->sz + 1 || vy < -2 || vy > vc->sy + 8) break;
    }
    return best;
}

float vcol_ground_y(const VoxelCol *vc, float wx, float wz, float ref_y, float rad, float h)
{
    float out_y = ref_y;
    if (vcol_walkable_step(vc, wx, wz, ref_y, 1.4f, rad, h, &out_y)) return out_y;
    float inv = 1.0f / vc->scale;
    int vx = (int)floorf((wx - vc->ox) * inv), vz = (int)floorf((wz - vc->oz) * inv);
    if (vx < 0 || vz < 0 || vx >= vc->sx || vz >= vc->sz) return ref_y;
    float best = ref_y, best_d = 1e9f;
    for (int vy = 0; vy < vc->sy; vy++) {
        float b[6];
        if (!vcol_cell_box(vc, vx, vy, vz, b)) continue;
        float top = b[4];
        if (!vcol_aabb_solid(vc, wx - rad * 0.85f, top + 0.03f, wz - rad * 0.85f,
                             wx + rad * 0.85f, top + h - 0.03f, wz + rad * 0.85f)) {
            float d = fabsf(top - ref_y);
            if (d < best_d) { best_d = d; best = top; }
        }
    }
    return best;
}

int vcol_walkable_step(const VoxelCol *vc, float wx, float wz, float from_y,
                       float step_up, float rad, float h, float *out_y)
{
    float inv = 1.0f / vc->scale;
    int vx0 = (int)floorf((wx - rad * 0.85f - vc->ox) * inv), vx1 = (int)floorf((wx + rad * 0.85f - vc->ox) * inv);
    int vz0 = (int)floorf((wz - rad * 0.85f - vc->oz) * inv), vz1 = (int)floorf((wz + rad * 0.85f - vc->oz) * inv);
    if (vx0 < 1 || vz0 < 1 || vx1 >= vc->sx - 1 || vz1 >= vc->sz - 1) return 0;

    int vy0 = (int)floorf((from_y - 3.2f - vc->oy) * inv), vy1 = (int)floorf((from_y + step_up + 0.1f - vc->oy) * inv);
    if (vy0 < 0) vy0 = 0; if (vy1 >= vc->sy) vy1 = vc->sy - 1;
    float best_y = -1e9f;
    for (int vy = vy1; vy >= vy0; vy--)
        for (int vz = vz0; vz <= vz1; vz++)
            for (int vx = vx0; vx <= vx1; vx++) {
                float b[6];
                if (!vcol_cell_box(vc, vx, vy, vz, b)) continue;
                float top = b[4];
                if (top <= from_y + step_up + 0.03f && top >= from_y - 3.2f && top > best_y &&
                    !vcol_aabb_solid(vc, wx - rad * 0.85f, top + 0.03f, wz - rad * 0.85f,
                                     wx + rad * 0.85f, top + h - 0.03f, wz + rad * 0.85f)) best_y = top;
            }
    if (best_y < -1e8f) return 0;
    if (out_y) *out_y = best_y;
    return 1;
}
