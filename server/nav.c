#include "nav.h"

#include <stdlib.h>
#include <string.h>

#define NAV_CELLS (MAP_MAX_W * MAP_MAX_H)

static uint16_t g_cost[NAV_CELLS];
static uint16_t f_cost[NAV_CELLS];
static int16_t  parent_idx[NAV_CELLS];
static float    node_y[NAV_CELLS];
static uint8_t  closed_set[NAV_CELLS];
static uint8_t  open_flag[NAV_CELLS];
static int16_t  open_list[NAV_CELLS];

int nav_find_path(const Map *m, int sx, int sz, float sy, int tx, int tz, NavPath *out)
{
    out->count = 0;
    if (sx < 1 || sz < 1 || sx >= m->w - 1 || sz >= m->h - 1) return 0;
    if (tx < 1 || tz < 1 || tx >= m->w - 1 || tz >= m->h - 1) return 0;

    int total = m->w * m->h;
    memset(closed_set, 0, (size_t)total);
    memset(open_flag, 0, (size_t)total);
    for (int i = 0; i < total; i++) { g_cost[i] = 65535; parent_idx[i] = -1; }

    int start = sz * m->w + sx;
    int goal = tz * m->w + tx;
    g_cost[start] = 0;
    f_cost[start] = (uint16_t)((abs(tx - sx) + abs(tz - sz)) * 10);
    node_y[start] = sy;
    open_list[0] = (int16_t)start;
    open_flag[start] = 1;
    int open_n = 1;

    // 8-direction navigation (prevents wall-hugging corner snags)
    static const int DX[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
    static const int DZ[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
    static const uint16_t DC[8] = { 10, 10, 10, 10, 14, 14, 14, 14 };

    int best_node = start, best_h = abs(tx - sx) + abs(tz - sz);
    int iters = 0;

    while (open_n > 0 && iters++ < 2400) {
        int bi = 0;
        for (int i = 1; i < open_n; i++)
            if (f_cost[open_list[i]] < f_cost[open_list[bi]]) bi = i;
        int cur = open_list[bi];
        open_list[bi] = open_list[--open_n];
        open_flag[cur] = 0;
        closed_set[cur] = 1;

        if (cur == goal) { best_node = cur; break; }

        int cx = cur % m->w, cz = cur / m->w;
        int h = abs(tx - cx) + abs(tz - cz);
        if (h < best_h) { best_h = h; best_node = cur; }

        int ok4[4] = { 0, 0, 0, 0 };
        for (int d = 0; d < 8; d++) {
            int nx = cx + DX[d], nz = cz + DZ[d];
            if (d >= 4) {
                // Only allow diagonal cut when both orthogonal flanks are open (no corner-clipping)
                int a = (DX[d] > 0) ? 0 : 1, b = (DZ[d] > 0) ? 2 : 3;
                if (!ok4[a] || !ok4[b]) continue;
            }
            float ny = 0.0f;
            if (!map_is_walkable_step(m, nx, nz, node_y[cur], &ny)) continue;
            if (d < 4) ok4[d] = 1;
            int ni = nz * m->w + nx;
            if (closed_set[ni]) continue;

            uint16_t ng = (uint16_t)(g_cost[cur] + DC[d]);
            if (ng < g_cost[ni]) {
                g_cost[ni] = ng;
                f_cost[ni] = (uint16_t)(ng + (abs(tx - nx) + abs(tz - nz)) * 10);
                parent_idx[ni] = (int16_t)cur;
                node_y[ni] = ny;
                if (!open_flag[ni] && open_n < NAV_CELLS) {
                    open_list[open_n++] = (int16_t)ni;
                    open_flag[ni] = 1;
                }
            }
        }
    }

    if (best_node == start) return 0;

    int rev[NAV_MAX_PATH * 2], rn = 0;
    for (int cur = best_node; cur != start && cur >= 0 && rn < NAV_MAX_PATH * 2; cur = parent_idx[cur])
        rev[rn++] = cur;
    for (int i = rn - 1; i >= 0 && out->count < NAV_MAX_PATH; i--) {
        out->gx[out->count] = rev[i] % m->w;
        out->gz[out->count] = rev[i] / m->w;
        out->count++;
    }
    return out->count > 0;
}
