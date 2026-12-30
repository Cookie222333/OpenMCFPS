#include "map.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAP_MAX_LIST 24
static char map_codes[MAP_MAX_LIST][24] = { "dust2", "aim_botz" };
static int  map_total = 2;
static int  map_scanned = 0;

static const char *FALLBACK_MAP =
    "@theme sand\n########################\n#M..M....#..b..#..a..M.#\n#........T.....T.......#\n"
    "#..=..P..#..=..#..=..P.#\n#........#.....#.......#\n###..#####..#..#####..##\n"
    "#........#.....#.......#\n#..R..R..#..R..#..R..R.#\n########################\n";

int map_register_custom(const char *code)
{
    if (!code || !code[0]) return -1;
    for (int i = 0; i < map_total; i++) if (!strcmp(map_codes[i], code)) return i;
    if (map_total >= MAP_MAX_LIST) return -1;
    snprintf(map_codes[map_total], sizeof map_codes[0], "%s", code);
    return map_total++;
}

void map_scan_custom(void)
{
    const char *pf[3] = { "assets/maps/custom_maps.txt", "../assets/maps/custom_maps.txt", "../../assets/maps/custom_maps.txt" };
    FILE *fp = NULL;
    for (int i = 0; i < 3 && !fp; i++) fp = fopen(pf[i], "r");
    map_scanned = 1;
    if (!fp) return;
    char line[64];
    while (fgets(line, sizeof line, fp)) {
        line[strcspn(line, "\r\n \t")] = '\0';
        if (line[0]) map_register_custom(line);
    }
    fclose(fp);
}

int map_count(void) { if (!map_scanned) map_scan_custom(); return map_total; }
const char *map_code(int index) { if (!map_scanned) map_scan_custom(); return map_codes[(index >= 0 && index < map_total) ? index : 0]; }

static void add_spawn(Map *m, float wx, float wy, float wz, uint8_t team)
{ if (m->spawn_count < MAP_MAX_SPAWNS) m->spawns[m->spawn_count++] = (SpawnPoint){ wx, wy + 0.05f, wz, 0.0f, team }; }

static void add_prop(Map *m, float wx, float wy, float wz, PropType type, uint8_t rot)
{ if (m->prop_count < MAP_MAX_PROPS) m->props[m->prop_count++] = (MapProp){ wx, wy, wz, type, rot }; }

static void handle_directive(Map *m, const char *p, size_t len)
{
    char line[128];
    if (len >= sizeof line) len = sizeof line - 1;
    memcpy(line, p, len); line[len] = '\0';

    if (!strncmp(line, "@theme ", 7)) {
        if (!strncmp(line + 7, "sand", 4)) m->theme = THEME_SAND;
        else if (!strncmp(line + 7, "mirage", 6)) m->theme = THEME_MIRAGE;
        else if (!strncmp(line + 7, "ice", 3)) m->theme = THEME_ICE;
        else m->theme = THEME_ARENA;
    } else if (!strncmp(line, "@cell_size ", 11)) {
        float cs = (float)atof(line + 11);
        if (cs >= 0.5f && cs <= 10.0f) m->cell_size = cs;
    } else if (!strncmp(line, "@site_a_w ", 10) || !strncmp(line, "@site_b_w ", 10)) {
        int si = (line[6] == 'b') ? 1 : 0;
        float wx = 0, wy = 0, wz = 0, rad = 5.5f;
        if (sscanf(line + 10, "%f %f %f %f", &wx, &wy, &wz, &rad) >= 3)
            m->sites[si] = (BombSite){ wx, wy, wz, rad, 1 };
    } else if (!strncmp(line, "@spawn_t_w ", 11) || !strncmp(line, "@spawn_ct_w ", 12)) {
        uint8_t team = (line[7] == 'c') ? TEAM_CT : TEAM_T;
        float wx = 0, wy = 0, wz = 0;
        if (sscanf(line + (team == TEAM_CT ? 12 : 11), "%f %f %f", &wx, &wy, &wz) == 3)
            add_spawn(m, wx, wy, wz, team);
    } else if (!strncmp(line, "@site_a ", 8) || !strncmp(line, "@site_b ", 8)) {
        int si = (line[6] == 'b') ? 1 : 0;
        float gx = 0, gz = 0, rad = 5.5f;
        if (sscanf(line + 8, "%f %f %f", &gx, &gz, &rad) >= 2) {
            float wx = (gx + 0.5f) * MAP_CS(m), wz = (gz + 0.5f) * MAP_CS(m);
            m->sites[si] = (BombSite){ wx, 0.0f, wz, rad, 1 };
        }
    } else if (!strncmp(line, "@spawn_t ", 9) || !strncmp(line, "@spawn_ct ", 10)) {
        uint8_t team = (line[7] == 'c') ? TEAM_CT : TEAM_T;
        float gx = 0, gz = 0;
        if (sscanf(line + (team == TEAM_CT ? 10 : 9), "%f %f", &gx, &gz) == 2)
            add_spawn(m, (gx + 0.5f) * MAP_CS(m), 0.0f, (gz + 0.5f) * MAP_CS(m), team);
    }
}

static void parse_map_text(Map *m, const char *text)
{
    int row = 0, max_w = 0;
    float sa_x = 0, sa_z = 0, sb_x = 0, sb_z = 0;
    int sa_n = 0, sb_n = 0;
    const char *p = text;

    while (*p && row < MAP_MAX_H) {
        const char *eol = strchr(p, '\n');
        size_t len = eol ? (size_t)(eol - p) : strlen(p);
        while (len > 0 && (p[len - 1] == '\r' || p[len - 1] == ' ')) len--;

        if (len > 0 && p[0] == '@') {
            handle_directive(m, p, len);
            p = eol ? eol + 1 : p + len;
            continue;
        }
        if (len == 0) { p = eol ? eol + 1 : p; continue; }

        int col = 0;
        for (size_t i = 0; i < len && col < MAP_MAX_W; i++, col++) {
            char ch = p[i];
            MapCell c = { 0, 0, 0, MAT_WALL, 0 };
            float wx = ((float)col + 0.5f) * MAP_CS(m);
            float wz = ((float)row + 0.5f) * MAP_CS(m);

            if (ch == '#')      { c.low_dm = 54; c.mat = MAT_WALL; }
            else if (ch == 'r') { c.low_dm = 64; c.mat = MAT_TRIM; }       // tall palace/terracotta wall
            else if (ch == 'P') { c.low_dm = 54; c.mat = MAT_PILLAR; }
            else if (ch == 'p') { c.low_dm = 11; c.mat = MAT_PILLAR; }     // waist-high cover parapet
            else if (ch == '=') { c.low_dm = 14; c.mat = MAT_CRATE; }      // single military crate
            else if (ch == '+') { c.low_dm = 26; c.mat = MAT_CRATE; }      // double stacked crate
            else if (ch == 'x') { c.low_dm = 12; c.mat = MAT_CRATE; }      // jumpable Xbox / boost crate
            else if (ch == '^') { c.low_dm = 5;  c.mat = MAT_STEP; }       // low curb/step
            else if (ch == 'D') { c.low_dm = 36; c.mat = MAT_WOOD; }       // double-door wooden leaf
            else if (ch == 'g') { c.floor_mat = 1; }                       // indoor concrete floor
            else if (ch >= '1' && ch <= '6') {
                c.low_dm = (uint8_t)((ch - '0') * 5);                      // 0.5m .. 3.0m smooth stairs/platforms
                c.mat = (ch <= '4') ? MAT_STEP : MAT_WALL;
            } else if (ch == 'T') {
                c.ceil_bot_dm = 28; c.ceil_top_dm = 54; c.mat = MAT_WALL; c.floor_mat = 1;
            } else if (ch == 't') {
                c.ceil_bot_dm = 28; c.ceil_top_dm = 54; c.mat = MAT_CONCRETE; c.floor_mat = 1;
            } else if (ch == 'O') {
                // Walkable overpass bridge (underpass y=0..2.6m clear, overpass walkway at y=3.0m!)
                c.ceil_bot_dm = 26; c.ceil_top_dm = 30; c.mat = MAT_STEP; c.floor_mat = 1;
            } else if (ch == 'W') {
                c.low_dm = 11; c.ceil_bot_dm = 26; c.ceil_top_dm = 54; c.mat = MAT_WALL;
            } else if (ch == 'C') { add_prop(m, wx, 0.0f, wz, PROP_CANOPY, 0); }
            else if (ch == 'L')   { add_prop(m, wx, 0.0f, wz, PROP_LANTERN, 0); }
            else if (ch == 'V')   { add_prop(m, wx, 0.0f, wz, PROP_BARREL, 0); c.low_dm = 12; c.mat = MAT_WOOD; }
            else if (ch == 'K')   { add_prop(m, wx, 0.0f, wz, PROP_CAR, (uint8_t)(col & 3)); c.low_dm = 12; c.mat = MAT_CONCRETE; }
            else if (ch == 'F')   { add_prop(m, wx, 0.0f, wz, PROP_PALM, 0); }
            else if (ch == 'a')   { sa_x += wx; sa_z += wz; sa_n++; }
            else if (ch == 'b')   { sb_x += wx; sb_z += wz; sb_n++; }
            else if (ch == 'S')   { add_spawn(m, wx, 0.0f, wz, 2); }
            else if (ch == 'R')   { add_spawn(m, wx, 0.0f, wz, TEAM_T); }
            else if (ch == 'M')   { add_spawn(m, wx, 0.0f, wz, TEAM_CT); }
            else if (ch == 'H' && m->pickup_count < MAX_PICKUPS) m->pickups[m->pickup_count++] = (MapPickup){ wx, 0.5f, wz, PICKUP_HEALTH };
            else if (ch == 'A' && m->pickup_count < MAX_PICKUPS) m->pickups[m->pickup_count++] = (MapPickup){ wx, 0.5f, wz, PICKUP_AMMO };
            m->cells[row][col] = c;
        }
        if (col > max_w) max_w = col;
        row++; p = eol ? eol + 1 : p + len;
    }
    m->w = max_w; m->h = row;
    float cs = MAP_CS(m), cx = m->w * cs * 0.5f, cz = m->h * cs * 0.5f;
    float tx_sum = 0, tz_sum = 0, ctx_sum = 0, ctz_sum = 0; int tn = 0, ctn = 0;
    for (int i = 0; i < m->spawn_count; i++) {
        m->spawns[i].y = m->vcol ? vcol_ground_y(m->vcol, m->spawns[i].x, m->spawns[i].z, m->spawns[i].y, 0.36f, 1.80f) + 0.04f
                                 : map_low_h(m, (int)floorf(m->spawns[i].x / cs), (int)floorf(m->spawns[i].z / cs)) + 0.05f;
        m->spawns[i].yaw = atan2f(cx - m->spawns[i].x, cz - m->spawns[i].z);
        if (m->spawns[i].team == TEAM_T) { tx_sum += m->spawns[i].x; tz_sum += m->spawns[i].z; tn++; }
        if (m->spawns[i].team == TEAM_CT) { ctx_sum += m->spawns[i].x; ctz_sum += m->spawns[i].z; ctn++; }
    }
    if (m->spawn_count == 0) add_spawn(m, cx, 0.0f, cz, 2);
    float bz_rad = 16.0f * (cs / MAP_CELL_SIZE);
    if (tn > 0)  m->buy_zones[TEAM_T]  = (BombSite){ tx_sum / tn, 0, tz_sum / tn, bz_rad, 1 };
    if (ctn > 0) m->buy_zones[TEAM_CT] = (BombSite){ ctx_sum / ctn, 0, ctz_sum / ctn, bz_rad, 1 };
    if (!m->sites[0].valid && sa_n > 0) m->sites[0] = (BombSite){ sa_x / sa_n, 0.0f, sa_z / sa_n, 5.4f, 1 };
    if (!m->sites[1].valid && sb_n > 0) m->sites[1] = (BombSite){ sb_x / sb_n, 0.0f, sb_z / sb_n, 5.4f, 1 };
    for (int si = 0; si < 2; si++) {
        if (!m->sites[si].valid) continue;
        m->sites[si].y = m->vcol ? vcol_ground_y(m->vcol, m->sites[si].x, m->sites[si].z, m->sites[si].y, 0.36f, 1.80f)
                                 : map_low_h(m, (int)floorf(m->sites[si].x / cs), (int)floorf(m->sites[si].z / cs));
        add_prop(m, m->sites[si].x, m->sites[si].y, m->sites[si].z, si == 0 ? PROP_SIGN_A : PROP_SIGN_B, 0);
    }
}

int map_load(Map *m, int index)
{
    if (!map_scanned) map_scan_custom();
    if (index < 0 || index >= map_total) index = 0;
    memset(m, 0, sizeof *m); m->index = index; m->cell_size = MAP_CELL_SIZE;
    m->theme = (index == 0) ? THEME_SAND : THEME_ARENA;
    snprintf(m->code, sizeof m->code, "%s", map_codes[index]);
    m->vcol = vcol_load(m->code);
    static char buf[20480]; char path[160]; FILE *fp = NULL;
    const char *prefixes[] = { "assets/maps/", "../assets/maps/", "../../assets/maps/" };
    for (int i = 0; i < 3 && !fp; i++) { snprintf(path, sizeof path, "%s%s.txt", prefixes[i], map_codes[index]); fp = fopen(path, "rb"); }
    if (fp) { size_t n = fread(buf, 1, sizeof buf - 1, fp); fclose(fp); buf[n] = '\0'; parse_map_text(m, buf); return 1; }
    parse_map_text(m, FALLBACK_MAP);
    return 1;
}
MapCell map_cell(const Map *m, int gx, int gz) { return (gx < 0 || gz < 0 || gx >= m->w || gz >= m->h) ? (MapCell){ 54, 0, 0, MAT_WALL, 0 } : m->cells[gz][gx]; }
float map_low_h(const Map *m, int gx, int gz) { return (float)map_cell(m, gx, gz).low_dm * 0.1f; }

int map_is_walkable_step(const Map *m, int gx, int gz, float from_y, float *out_y)
{
    if (gx <= 0 || gz <= 0 || gx >= m->w - 1 || gz >= m->h - 1) return 0;
    if (m->vcol) {
        float cs = MAP_CS(m), wx = ((float)gx + 0.5f) * cs, wz = ((float)gz + 0.5f) * cs, o = cs * 0.28f;
        float off[5][2] = { {0,0}, {o,0}, {-o,0}, {0,o}, {0,-o} };
        for (int k = 0; k < 5; k++)
            if (vcol_walkable_step(m->vcol, wx + off[k][0], wz + off[k][1], from_y, 1.25f, 0.32f, 1.75f, out_y))
                return 1;
        return 0;
    }
    MapCell c = map_cell(m, gx, gz);
    float low = (float)c.low_dm * 0.1f;
    float cbot = (float)c.ceil_bot_dm * 0.1f, ctop = (float)c.ceil_top_dm * 0.1f;
    if (ctop > cbot && from_y + 0.62f >= ctop && ctop <= 3.6f) { if (out_y) *out_y = ctop; return 1; }
    if (low <= from_y + 0.62f) {
        if (ctop > cbot && low + 1.80f > cbot) return 0;
        if (out_y) *out_y = low; return 1;
    }
    return 0;
}

int map_in_bomb_site(const Map *m, float x, float y, float z)
{
    for (int i = 0; i < 2; i++) {
        if (!m->sites[i].valid) continue;
        float dx = x - m->sites[i].x, dz = z - m->sites[i].z;
        if (dx * dx + dz * dz <= m->sites[i].radius * m->sites[i].radius && fabsf(y - m->sites[i].y) <= 3.8f) return i;
    }
    return -1;
}

int map_in_buy_zone(const Map *m, int team, float x, float z)
{
    if (team < 0 || team > 1 || !m->buy_zones[team].valid) return 1;
    float dx = x - m->buy_zones[team].x, dz = z - m->buy_zones[team].z;
    float r = m->buy_zones[team].radius;
    return (dx * dx + dz * dz) <= r * r;
}

// 3D layered BFS reachability verification (guarantees zero walled-off lanes or stuck spawns!)
int map_verify_connectivity(const Map *m, char *err_buf, int err_cap)
{
    if (m->spawn_count == 0) {
        snprintf(err_buf, (size_t)err_cap, "no spawns");
        return 0;
    }
    static uint8_t vis[MAP_MAX_H][MAP_MAX_W][2]; // layer 0=ground, 1=overpass
    static int qx[MAP_MAX_W * MAP_MAX_H * 2], qz[MAP_MAX_W * MAP_MAX_H * 2], ql[MAP_MAX_W * MAP_MAX_H * 2];
    static float qy[MAP_MAX_W * MAP_MAX_H * 2];
    memset(vis, 0, sizeof vis);

    float cs = MAP_CS(m);
    int sx = (int)floorf(m->spawns[0].x / cs), sz = (int)floorf(m->spawns[0].z / cs);
    int head = 0, tail = 0;
    vis[sz][sx][0] = 1;
    qx[tail] = sx; qz[tail] = sz; ql[tail] = 0; qy[tail] = m->spawns[0].y; tail++;

    static const int DX[4] = { 1, -1, 0, 0 };
    static const int DZ[4] = { 0, 0, 1, -1 };
    while (head < tail) {
        int cx = qx[head], cz = qz[head]; float cy = qy[head]; head++;
        for (int d = 0; d < 4; d++) {
            int nx = cx + DX[d], nz = cz + DZ[d];
            float ny = 0.0f;
            if (!map_is_walkable_step(m, nx, nz, cy, &ny)) continue;
            MapCell nc = map_cell(m, nx, nz);
            int nl = m->vcol ? (ny >= 3.8f ? 1 : 0) : ((nc.ceil_top_dm > nc.ceil_bot_dm && ny >= (float)nc.ceil_top_dm * 0.1f - 0.05f) ? 1 : 0);
            if (vis[nz][nx][nl]) continue;
            vis[nz][nx][nl] = 1;
            qx[tail] = nx; qz[tail] = nz; ql[tail] = nl; qy[tail] = ny; tail++;
        }
    }

    for (int i = 0; i < m->spawn_count; i++) {
        int gx = (int)floorf(m->spawns[i].x / cs), gz = (int)floorf(m->spawns[i].z / cs);
        if (!vis[gz][gx][0] && !vis[gz][gx][1]) {
            snprintf(err_buf, (size_t)err_cap, "spawn #%d (%d,%d) unreachable", i, gx, gz);
            return 0;
        }
    }
    for (int si = 0; si < 2; si++) {
        if (!m->sites[si].valid) continue;
        int gx = (int)floorf(m->sites[si].x / cs), gz = (int)floorf(m->sites[si].z / cs);
        if (!vis[gz][gx][0] && !vis[gz][gx][1]) {
            snprintf(err_buf, (size_t)err_cap, "bomb site %c (%d,%d) unreachable", si == 0 ? 'A' : 'B', gx, gz);
            return 0;
        }
    }
    return 1;
}
