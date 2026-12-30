#include "mc_jar.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static McBlockInfo    g_blocks[MC_MAX_BLOCKS];
static int            g_count = 1; // 0 = air
static int            g_jar_cnt = 0;
static unsigned char *g_pixels = NULL;
static Texture2D      g_atlas = { 0 };
static int            g_inited = 0, g_atlas_dirty = 0;
static char           g_jar_path[512] = { 0 };

static uint32_t vh(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; return x ^ (x >> 16); }

static void core_tile_pixel(int id, int px, int py, unsigned char *rgba)
{
    static const unsigned char BASE[33][3] = {
        {0,0,0},
        {214,190,138}, {224,202,152}, {206,180,126}, {198,172,118},
        {182,102,58},  {152,92,68},   {176,104,64},  {108,96,92},
        {126,126,128}, {132,130,126}, {112,124,104}, {118,118,120},
        {168,132,82},  {118,86,52},   {102,74,44},   {82,58,36},
        {178,56,48},   {226,186,54},  {52,134,158},  {232,228,220},
        {64,68,76},    {156,162,170}, {228,224,216}, {196,202,210},
        {68,124,48},   {74,132,54},   {222,204,152}, {134,104,74},
        {248,214,122}, {162,212,238}, {72,76,84},    {46,152,228}
    };
    int br = BASE[id][0], bg = BASE[id][1], bb = BASE[id][2];
    int n = (int)(vh((uint32_t)(id * 997 + py * 37 + px * 17)) & 31) - 16;
    int delta = n / 2;
    if (id == 1 || id == 2 || id == 27) { if (py % 4 == 0) delta -= 10; if (id == 2) delta = n / 4; }
    else if (id == 3) { if (px == 0 || py == 0 || px == 15 || py == 15) delta -= 22; else if (py == 7) delta -= 14; }
    else if (id == 4) {
        if (px == 0 || py == 0 || px == 15 || py == 15 || py == 4 || py == 11) delta -= 20;
        if (py >= 5 && py <= 10 && ((px == 4 || px == 11) || (py == 6 && px >= 5 && px <= 10))) delta -= 32;
    } else if (id >= 9 && id <= 12) {
        if (id == 9) { if (((px + py * 2) % 5 == 0) || ((px * 3 + py) % 7 == 0)) delta -= 20; }
        else {
            if (py == 0 || py == 8 || ((py < 8) ? (px == 0) : (px == 8))) delta -= 30;
            if (id == 11 && ((vh((uint32_t)(px * 13 + py * 29)) & 7) == 0)) { br = 78; bg = 114; bb = 64; }
            if (id == 12 && (px == 4 || px == 11 || py == 4 || py == 11)) delta -= 18;
        }
    } else if (id >= 13 && id <= 16) {
        if (id == 15) { if (px % 3 == 0) delta -= 16; }
        else {
            if (py == 0 || py == 4 || py == 8 || py == 12) delta -= 24;
            else if (px % 11 == ((py / 4) * 5) % 11) delta -= 16;
        }
    } else if (id >= 17 && id <= 20) { delta = ((px + py) & 1) ? (n / 3 + 6) : (n / 3 - 5); }
    else if (id == 23 || id == 24) { if (px == 0 || py == 0 || px == 15 || py == 15) delta -= 16; }
    else if (id == 25) { if ((vh((uint32_t)(px * 19 + py * 43)) & 3) == 0) delta -= 26; }
    else if (id == 29) { delta = (px == 0 || py == 0 || px == 15 || py == 15) ? -48 : ((((px + 1) / 4 + (py + 1) / 4) & 1) ? 18 : -10); }
    else if (id == 30) {
        int f = (px == 0 || py == 0 || px == 15 || py == 15);
        rgba[0] = f ? 196 : 162; rgba[1] = f ? 228 : 212; rgba[2] = f ? 244 : 238; rgba[3] = f ? 235 : 155;
        return;
    } else if (id == 31) {
        delta = (px == 0 || px == 7 || px == 8 || px == 15 || py == 0 || py == 15) ? 10 : -24;
    } else if (id == 32) {
        int wave = ((px + py * 2) % 8 < 2 || (px * 2 - py + 32) % 9 == 0) ? 24 : -6;
        rgba[0] = (unsigned char)(38 + wave); rgba[1] = (unsigned char)(156 + wave);
        rgba[2] = (unsigned char)(230 + (wave > 0 ? 18 : -8)); rgba[3] = 190;
        return;
    }
    int r = br + delta, g = bg + delta, b = bb + delta;
    rgba[0] = (unsigned char)(r < 0 ? 0 : (r > 255 ? 255 : r));
    rgba[1] = (unsigned char)(g < 0 ? 0 : (g > 255 ? 255 : g));
    rgba[2] = (unsigned char)(b < 0 ? 0 : (b > 255 ? 255 : b));
    rgba[3] = 255;
}

static void fallback_tile(const char *name, unsigned char *rgba16x16)
{
    uint32_t h = 2166136261u;
    for (const char *p = name; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
    int br = 80 + (int)(h & 127), bg = 80 + (int)((h >> 8) & 127), bb = 80 + (int)((h >> 16) & 127);
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            int d = (int)(vh(h + (uint32_t)(y * 31 + x * 13)) & 31) - 16;
            if (x == 0 || y == 0 || x == 15 || y == 15) d -= 18;
            unsigned char *o = &rgba16x16[(y * 16 + x) * 4];
            int r = br + d, g = bg + d, b = bb + d;
            o[0] = (unsigned char)(r < 0 ? 0 : (r > 255 ? 255 : r));
            o[1] = (unsigned char)(g < 0 ? 0 : (g > 255 ? 255 : g));
            o[2] = (unsigned char)(b < 0 ? 0 : (b > 255 ? 255 : b));
            o[3] = 255;
        }
    }
}

static int has_any(const char *s, const char *const *kw, int n)
{
    for (int i = 0; i < n; i++) if (strstr(s, kw[i])) return 1;
    return 0;
}

uint8_t mc_jar_classify(const char *name)
{
    static const char *const K_WOOD[] = { "planks","log","wood","oak","spruce","birch","jungle","acacia","cherry","mangrove","bamboo","door","trapdoor","shelf","barrel","bookshelf","crate","crafting","chest","ladder","fence","sign" };
    static const char *const K_NAT[]  = { "grass","dirt","sand","gravel","leaves","flower","sapling","moss","snow","ice","clay","mud","water","lava","coral","mushroom","pumpkin","melon","cactus","vine","fern","tulip","orchid","poppy","rose","azalea","lily","kelp","dripstone","podzol","mycelium","hay","bamboo_stalk","sugar_cane","crop","wheat","carrot","potato","berry","flower" };
    static const char *const K_MET[]  = { "iron","gold","diamond","emerald","copper","redstone","rail","piston","observer","dispenser","dropper","hopper","lamp","ore","anvil","chain","lantern","bell","furnace","crafter","smoker","blast","beacon","brewing","cauldron","grindstone","smithing","lever","comparator","repeater","target","tnt","raw_" };
    static const char *const K_COL[]  = { "wool","terracotta","concrete","carpet","bed","shulker","glazed" };
    static const char *const K_NETH[] = { "glass","nether","end_","purpur","obsidian","soul_","crimson","warped","glowstone","shroomlight","amethyst","sculk","candle","magma","basalt","blackstone","quartz","ancient_debris","respawn","chorus","portal","prismarine","sea_lantern" };
    static const char *const K_STN[]  = { "stone","brick","deepslate","cobble","granite","diorite","andesite","tuff","calcite","bedrock","slate","pillar","polished","chiseled","smooth","cracked","mossy","tile" };
    if (has_any(name, K_COL, (int)(sizeof K_COL / sizeof K_COL[0]))) return MC_CAT_COLOR;
    if (has_any(name, K_NETH, (int)(sizeof K_NETH / sizeof K_NETH[0]))) return MC_CAT_NETHER;
    if (has_any(name, K_MET, (int)(sizeof K_MET / sizeof K_MET[0]))) return MC_CAT_METAL;
    if (has_any(name, K_WOOD, (int)(sizeof K_WOOD / sizeof K_WOOD[0]))) return MC_CAT_WOOD;
    if (has_any(name, K_NAT, (int)(sizeof K_NAT / sizeof K_NAT[0]))) return MC_CAT_NATURE;
    if (has_any(name, K_STN, (int)(sizeof K_STN / sizeof K_STN[0]))) return MC_CAT_STONE;
    return MC_CAT_STONE;
}

static void write_tile_pixels(int id, const unsigned char *rgba16x16)
{
    int aw = MC_ATL_COLS * MC_TILE_PX;
    int cx = (id % MC_ATL_COLS) * MC_TILE_PX, cy = (id / MC_ATL_COLS) * MC_TILE_PX;
    unsigned int sr = 0, sg = 0, sb = 0, cnt = 0;
    int has_alpha = 0;
    for (int y = 0; y < MC_TILE_PX; y++) {
        for (int x = 0; x < MC_TILE_PX; x++) {
            const unsigned char *s = &rgba16x16[(y * 16 + x) * 4];
            unsigned char *d = &g_pixels[((cy + y) * aw + (cx + x)) * 4];
            d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = s[3];
            if (s[3] < 245) has_alpha = 1;
            if (s[3] > 20) { sr += s[0]; sg += s[1]; sb += s[2]; cnt++; }
        }
    }
    if (cnt == 0) cnt = 1;
    g_blocks[id].avg_col = (Color){ (unsigned char)(sr / cnt), (unsigned char)(sg / cnt), (unsigned char)(sb / cnt), 255 };
    g_blocks[id].is_cutout = (uint8_t)has_alpha;
    g_atlas_dirty = 1;
}

int mc_jar_register_rgba(const char *name, const unsigned char *rgba16x16, int from_jar)
{
    if (!name || !name[0]) return 0;
    for (int i = 1; i < g_count; i++) {
        if (strcmp(g_blocks[i].name, name) == 0) {
            if (from_jar && rgba16x16) {
                write_tile_pixels(i, rgba16x16);
                if (!g_blocks[i].from_jar) { g_blocks[i].from_jar = 1; g_jar_cnt++; }
            }
            return i;
        }
    }
    if (g_count >= MC_MAX_BLOCKS) return 0;
    int id = g_count++;
    snprintf(g_blocks[id].name, sizeof g_blocks[id].name, "%s", name);
    g_blocks[id].cat = (id <= 32) ? MC_CAT_CORE : mc_jar_classify(name);
    g_blocks[id].from_jar = (uint8_t)(from_jar ? 1 : 0);
    g_blocks[id].is_water = (strstr(name, "water") != NULL) ? 1 : 0;
    g_blocks[id].is_glow = (strstr(name, "glow") || strstr(name, "lantern") || strstr(name, "lamp") ||
                            strstr(name, "lava") || strstr(name, "shroomlight") || strstr(name, "torch") ||
                            strstr(name, "froglight") || strstr(name, "magma")) ? 1 : 0;
    if (from_jar) g_jar_cnt++;
    unsigned char tmp[16 * 16 * 4];
    if (!rgba16x16) { fallback_tile(name, tmp); rgba16x16 = tmp; }
    else if (g_blocks[id].is_water && from_jar) {
        for (int k = 0; k < 256; k++) {
            int l = rgba16x16[k * 4 + 1];
            tmp[k * 4 + 0] = (unsigned char)((l * 52) / 255);
            tmp[k * 4 + 1] = (unsigned char)((l * 164) / 255);
            tmp[k * 4 + 2] = (unsigned char)((l * 242) / 255);
            tmp[k * 4 + 3] = 196;
        }
        rgba16x16 = tmp;
    }
    write_tile_pixels(id, rgba16x16);
    if (g_blocks[id].is_water) g_blocks[id].is_cutout = 1;
    return id;
}

void mc_jar_upload_atlas(void)
{
    if (!g_pixels) return;
    int aw = MC_ATL_COLS * MC_TILE_PX, ah = MC_ATL_ROWS * MC_TILE_PX;
    if (g_atlas.id == 0) {
        Image img = { g_pixels, aw, ah, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
        g_atlas = LoadTextureFromImage(img);
        SetTextureFilter(g_atlas, TEXTURE_FILTER_POINT);
    } else if (g_atlas_dirty) {
        UpdateTexture(g_atlas, g_pixels);
    }
    g_atlas_dirty = 0;
}

void mc_jar_init(void)
{
    if (g_inited) return;
    int aw = MC_ATL_COLS * MC_TILE_PX, ah = MC_ATL_ROWS * MC_TILE_PX;
    g_pixels = (unsigned char *)calloc((size_t)(aw * ah * 4), 1);
    memset(g_blocks, 0, sizeof g_blocks);
    g_count = 1; g_jar_cnt = 0;
    static const char *CORE_NAMES[33] = {
        "air", "core_sandstone", "core_smooth_sandstone", "core_cut_sandstone", "core_chiseled_sandstone",
        "core_red_sandstone", "core_terracotta", "core_orange_terracotta", "core_gray_terracotta",
        "core_cobblestone", "core_stone_bricks", "core_mossy_bricks", "core_chiseled_stone",
        "core_oak_planks", "core_spruce_planks", "core_oak_log", "core_dark_oak_planks",
        "core_red_wool", "core_yellow_wool", "core_cyan_wool", "core_white_wool",
        "core_gray_concrete", "core_light_gray_concrete", "core_quartz_block", "core_iron_block",
        "core_oak_leaves", "core_cactus", "core_sand", "core_dirt",
        "core_glowstone", "core_glass", "core_iron_bars", "core_water"
    };
    unsigned char tile[16 * 16 * 4];
    for (int id = 1; id <= 32; id++) {
        for (int y = 0; y < 16; y++)
            for (int x = 0; x < 16; x++)
                core_tile_pixel(id, x, y, &tile[(y * 16 + x) * 4]);
        mc_jar_register_rgba(CORE_NAMES[id], tile, 0);
    }
    g_blocks[29].is_glow = 1;
    g_blocks[30].is_cutout = 1;
    g_blocks[32].is_cutout = 1; g_blocks[32].is_water = 1;
    g_inited = 1;
    mc_jar_auto_load();
    mc_jar_upload_atlas();
}

void mc_jar_shutdown(void)
{
    if (g_atlas.id > 0) { UnloadTexture(g_atlas); g_atlas.id = 0; }
    if (g_pixels) { free(g_pixels); g_pixels = NULL; }
    g_inited = 0; g_count = 1; g_jar_cnt = 0;
}

int mc_jar_find_or_add(const char *name)
{
    if (!g_inited) mc_jar_init();
    if (!name || !name[0]) return 1;
    for (int i = 1; i < g_count; i++)
        if (strcmp(g_blocks[i].name, name) == 0) return i;
    int id = mc_jar_register_rgba(name, NULL, 0);
    if (id > 0) mc_jar_upload_atlas();
    return id > 0 ? id : 1;
}

const char *mc_jar_loaded_path(void) { return g_jar_path; }
int         mc_jar_block_count(void) { return g_count; }
int         mc_jar_loaded_from_jar(void) { return g_jar_cnt; }
const McBlockInfo *mc_jar_info(int id) { return (id > 0 && id < g_count) ? &g_blocks[id] : &g_blocks[0]; }
Texture2D   mc_jar_atlas(void) { if (!g_inited) mc_jar_init(); return g_atlas; }

Rectangle mc_jar_tile_src(int id)
{
    if (id <= 0 || id >= g_count) id = 1;
    return (Rectangle){ (float)((id % MC_ATL_COLS) * MC_TILE_PX),
                        (float)((id / MC_ATL_COLS) * MC_TILE_PX),
                        (float)MC_TILE_PX, (float)MC_TILE_PX };
}

const char *mc_jar_cat_name(int cat)
{
    static const char *CN[MC_CAT_COUNT] = { "全部", "基础32", "石材", "木材", "自然", "金属红石", "羊毛陶瓦", "玻璃/下界" };
    return (cat >= 0 && cat < MC_CAT_COUNT) ? CN[cat] : "全部";
}

void mc_jar_save_path_cfg(const char *jar_path)
{
    if (!jar_path) return;
    snprintf(g_jar_path, sizeof g_jar_path, "%s", jar_path);
    FILE *fp = fopen("openmcfps_editor.ini", "w");
    if (fp) { fprintf(fp, "mc_jar=%s\n", g_jar_path); fclose(fp); }
}
