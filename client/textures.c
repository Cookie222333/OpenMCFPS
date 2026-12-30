#include "textures.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static Texture2D tex[THEME_COUNT][TEX_COUNT];
static int       theme_built[THEME_COUNT];
static int       cur_quality = 2; // 0=128, 1=256, 2=512
static int       tex_gen = 1;
static int       ready = 0;

static int res_for_quality(int q) { return (q <= 0) ? 128 : (q == 1 ? 256 : 512); }

static uint32_t hash_u(int x, int y, uint32_t seed)
{
    uint32_t h = (uint32_t)(x * 374761393 + y * 668265263) ^ seed;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static Color shade(Color c, int d)
{
    int r = c.r + d, g = c.g + d, b = c.b + d;
    if (r < 0) r = 0; if (r > 255) r = 255;
    if (g < 0) g = 0; if (g > 255) g = 255;
    if (b < 0) b = 0; if (b > 255) b = 255;
    return (Color){ (unsigned char)r, (unsigned char)g, (unsigned char)b, 255 };
}

typedef struct {
    Color floor1, floor2, wall, mortar, crate, pillar, accent, step, wood, trim, conc;
} ThemePal;

static const ThemePal PALS[THEME_COUNT] = {
    // THEME_SAND (CS2 Dust2 sunlit sandstone + weathered plaster + bolted crates)
    { {220,196,152,255}, {206,182,138,255}, {232,210,168,255}, {162,138,100,255},
      {148,100,56,255},  {208,182,136,255}, {180,80,54,255},   {196,174,132,255},
      {118,76,42,255},   {186,96,64,255},   {148,146,140,255} },
    // THEME_MIRAGE
    { {208,186,148,255}, {192,170,134,255}, {226,188,146,255}, {164,126,94,255},
      {154,106,58,255},  {230,216,192,255}, {56,138,156,255},  {190,168,136,255},
      {128,82,46,255},   {196,104,70,255},  {138,140,144,255} },
    // THEME_ICE
    { {168,210,242,255}, {152,196,232,255}, {118,168,218,255}, {68,112,158,255},
      {126,90,56,255},   {206,234,252,255}, {76,220,246,255},  {186,218,244,255},
      {92,106,124,255},  {74,126,184,255},  {108,122,138,255} },
    // THEME_ARENA (Aim_Botz clean concrete + orange/amber calibration grid!)
    { {126,132,140,255}, {114,120,128,255}, {158,164,174,255}, {86,92,102,255},
      {162,114,62,255},  {132,140,152,255}, {238,164,46,255},  {142,148,158,255},
      {122,86,54,255},   {212,126,42,255},  {108,114,122,255} }
};

// Resolution-independent architectural texel shader (scales identically across 128x / 256x / 512x!)
static Texture2D make_tex(int th, TexId id, int S)
{
    const ThemePal *p = &PALS[th];
    int scale = S / 128; // 1=128x, 2=256x, 4=512x
    Image img = GenImageColor(S, S, GRAY);
    Color *pix = (Color *)img.data;

    for (int y = 0; y < S; y++) {
        int vy = y / scale;
        int fine_y = y;
        for (int x = 0; x < S; x++) {
            int vx = x / scale;
            // Multi-octave noise scales up sharply at 256x and 512x!
            int ultra = (scale >= 2) ? ((int)(hash_u(x, fine_y, (uint32_t)(th * 71 + id) * 211u) % 7u) - 3) : 0;
            int micro = (int)(hash_u(vx, vy, (uint32_t)(th * 43 + id) * 131u + 7u) % 11u) - 5;
            int grain = (int)(hash_u(vx / 4, vy / 4, (uint32_t)(th * 19 + id) * 53u) % 13u) - 6;
            int patch = (int)(hash_u(vx / 16, vy / 16, (uint32_t)(th * 7 + id) * 97u) % 11u) - 5;
            int n = ultra + micro + grain / 2 + patch / 2;
            Color c = p->wall;

            if (id == TEX_FLOOR) {
                int gx = vx % 64, gy = vy % 64;
                int fx = x % (64 * scale), fy = y % (64 * scale);
                int tile = ((vx / 64) + (vy / 64)) & 1;
                c = tile ? p->floor1 : p->floor2;
                if (fx <= 1 || fy <= 1 || gx == 0 || gy == 0) c = shade(c, -30);
                else if (fx <= 2 * scale || fy <= 2 * scale) c = shade(c, 12);
                else if (gx == 63 || gy == 63) c = shade(c, -12);
                if (tile && abs((gx - 22) - (gy - 18) / 2) == 0 && gx > 14 && gx < 46)
                    c = shade(c, (scale >= 2 && ((x + y) & 1)) ? -20 : -13);
                // Aim_Botz clean meter-grid tick marks on arena floor
                if (th == THEME_ARENA && (gx == 32 || gy == 32) && ((vx + vy) % 6 < 2))
                    c = shade(c, 16);
            } else if (id == TEX_WALL) {
                int row = vy / 32;
                int bx = (vx + (row & 1) * 32) % 64;
                int by = vy % 32;
                int bfx = (x + (row & 1) * 32 * scale) % (64 * scale);
                int bfy = y % (32 * scale);
                if (bfx <= scale || bfy <= scale) c = p->mortar;
                else if (bfx <= scale * 2 + 1 || bfy <= scale * 2 + 1) c = shade(p->wall, 15);
                else if (by == 31 || bx == 63) c = shade(p->wall, -16);
                else c = shade(p->wall, ((row * 7 + (vx / 64) * 5) % 9) - 4);
                // Dust weathering / sandstone strata bands
                if (scale >= 2 && (y % (16 * scale) == 0)) c = shade(c, -6);
                if (vy >= 108) c = shade(p->mortar, 6 - (vy - 108) / 2);
                if (vy >= 12 && vy <= 18) c = shade(p->wall, -14);
                if (th == THEME_ARENA && vy >= 58 && vy <= 64) c = p->accent;
            } else if (id == TEX_CRATE) {
                int frame = (vx < 12 || vx >= 116 || vy < 12 || vy >= 116);
                int inner = (vx == 12 || vx == 13 || vx == 114 || vx == 115 ||
                             vy == 12 || vy == 13 || vy == 114 || vy == 115);
                int diag  = (abs(vx - vy) <= 6 || abs(vx + vy - 127) <= 6);
                int plank = (vy % 22 == 0 || (scale >= 2 && (y % (22 * scale) <= 1)));
                int wood_g = (int)(hash_u(x / (2 * scale + 1), fine_y / scale, 733u) % 11u) - 5;
                c = frame ? shade(p->crate, -28) : (inner ? shade(p->crate, -48) :
                    (diag ? shade(p->crate, -16) : (plank ? shade(p->crate, -24) : shade(p->crate, wood_g))));
                if ((vx < 16 || vx >= 112) && (vy < 16 || vy >= 112)) {
                    c = (Color){ 62, 68, 76, 255 };
                    int rx = vx < 16 ? vx : 127 - vx, ry = vy < 16 ? vy : 127 - vy;
                    if (rx >= 5 && rx <= 8 && ry >= 5 && ry <= 8) c = (Color){ 136, 144, 156, 255 };
                }
            } else if (id == TEX_PILLAR) {
                int flute = (vx % 16 <= 1 || vx % 16 >= 14);
                int cap = (vy < 14 || vy >= 114);
                int band = (vy >= 54 && vy <= 68);
                c = band ? p->accent : (cap ? shade(p->pillar, -18) : (flute ? shade(p->pillar, -16) : p->pillar));
            } else if (id == TEX_STEP) {
                int tread = (vy % 32 <= 2);
                int nosing = (vy % 32 == 3 || vy % 32 == 4);
                int grip = (vy % 32 >= 6 && vy % 32 <= 10 && (vx % 8 < 4));
                c = tread ? shade(p->step, -28) : (nosing ? shade(p->step, 16) : (grip ? shade(p->step, -10) : p->step));
            } else if (id == TEX_WOOD) {
                int seam = (vx % 32 <= 1);
                int bar = (vy >= 20 && vy <= 30) || (vy >= 96 && vy <= 106);
                int rivet = bar && ((vx % 32) >= 14 && (vx % 32) <= 17) && ((vy >= 23 && vy <= 26) || (vy >= 99 && vy <= 102));
                int wgrain = (int)(hash_u(x / 3, fine_y / (6 * scale), 911u) % 15u) - 7;
                c = rivet ? (Color){ 48, 52, 60, 255 } :
                    (bar ? shade(p->wood, -28) : (seam ? shade(p->wood, -36) : shade(p->wood, wgrain)));
            } else if (id == TEX_TRIM) {
                int pat = ((vx / 16 + vy / 16) & 1) ? 8 : -8;
                int line = (vy <= 2 || vy >= 125 || (vy >= 63 && vy <= 65));
                c = line ? shade(p->trim, -26) : shade(p->trim, pat);
            } else if (id == TEX_CONCRETE) {
                int seam = (vx <= 1 || vy <= 1 || (vy >= 63 && vy <= 64));
                int stain = (vy > 96) ? -(vy - 96) / 2 : 0;
                int bolt = ((vx == 10 || vx == 117) && (vy == 10 || vy == 74));
                c = bolt ? shade(p->conc, -36) : (seam ? shade(p->conc, -22) : shade(p->conc, stain));
            }
            pix[y * S + x] = shade(c, n);
        }
    }
    Texture2D t = LoadTextureFromImage(img);
    GenTextureMipmaps(&t);
    SetTextureFilter(t, cur_quality == 0 ? TEXTURE_FILTER_BILINEAR : TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(t, TEXTURE_WRAP_REPEAT);
    UnloadImage(img);
    return t;
}

static void ensure_theme(MapTheme theme)
{
    int th = (int)theme;
    if (th < 0 || th >= THEME_COUNT) th = 0;
    if (theme_built[th]) return;
    int S = res_for_quality(cur_quality);
    for (int i = 0; i < TEX_COUNT; i++) tex[th][i] = make_tex(th, (TexId)i, S);
    theme_built[th] = 1;
}

void textures_init(int quality)
{
    if (ready) { textures_set_quality(quality); return; }
    cur_quality = quality < 0 ? 0 : (quality > 3 ? 3 : quality);
    memset(theme_built, 0, sizeof theme_built);
    ready = 1;
}

void textures_shutdown(void)
{
    if (!ready) return;
    for (int th = 0; th < THEME_COUNT; th++) {
        if (!theme_built[th]) continue;
        for (int i = 0; i < TEX_COUNT; i++) UnloadTexture(tex[th][i]);
        theme_built[th] = 0;
    }
    ready = 0;
}

void textures_set_quality(int quality)
{
    int q = quality < 0 ? 0 : (quality > 3 ? 3 : quality);
    if (ready && q == cur_quality) return;
    textures_shutdown();
    cur_quality = q;
    tex_gen++;
    ready = 1;
}

int textures_resolution(void) { return res_for_quality(cur_quality); }
int textures_generation(void) { return tex_gen; }

Texture2D textures_get(MapTheme theme, TexId id)
{
    if (!ready) textures_init(cur_quality);
    int th = (int)theme; if (th < 0 || th >= THEME_COUNT) th = 0;
    if (id < 0 || id >= TEX_COUNT) id = TEX_WALL;
    ensure_theme((MapTheme)th);
    return tex[th][id];
}

Color theme_sky_color(MapTheme theme)
{
    if (theme == THEME_SAND)   return (Color){ 136, 188, 236, 255 };
    if (theme == THEME_MIRAGE) return (Color){ 122, 180, 236, 255 };
    if (theme == THEME_ICE)    return (Color){ 44,  92,  146, 255 };
    return (Color){ 106, 138, 178, 255 };
}
