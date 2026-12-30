#include "mc_skin.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mc_http.h"

#define SKIN_CACHE_CAP 16

typedef struct {
    int            used;
    char           key[24];
    char           name[24];
    volatile int   state; // 0=idle, 1=fetching, 2=downloaded_ready, 3=uploaded, 4=failed
    uint8_t       *skin_png;
    size_t         skin_len;
    uint8_t       *cape_png;
    size_t         cape_len;
    int            is_slim;
    McSkin         gpu;
} SkinEntry;

static SkinEntry entries[SKIN_CACHE_CAP];
static McSkin    default_skin;
static int       skin_ready = 0;

static void lower_key(const char *src, char out[24])
{
    size_t i = 0;
    for (; src && src[i] && i < 23; i++) out[i] = (char)tolower((unsigned char)src[i]);
    out[i] = 0;
}

static int valid_mc_name(const char *s)
{
    size_t n = s ? strlen(s) : 0;
    if (n < 3 || n > 16) return 0;
    for (size_t i = 0; i < n; i++) {
        char c = s[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'))
            return 0;
    }
    return 1;
}

static void upgrade_http_url(char *url)
{
    if (!strncmp(url, "http://", 7)) {
        char tmp[512];
        snprintf(tmp, sizeof tmp, "https://%s", url + 7);
        snprintf(url, 512, "%s", tmp);
    }
}

static void ensure_cache_dir(void) { mc_mkdir_cache(); }

static uint8_t *read_file_all(const char *path, size_t *out_len)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (sz <= 0 || sz > 1024 * 1024) { fclose(fp); return NULL; }
    uint8_t *b = (uint8_t *)malloc((size_t)sz);
    if (!b || fread(b, 1, (size_t)sz, fp) != (size_t)sz) { free(b); fclose(fp); return NULL; }
    fclose(fp); *out_len = (size_t)sz; return b;
}

static void write_file_all(const char *path, const uint8_t *buf, size_t len)
{
    ensure_cache_dir();
    FILE *fp = fopen(path, "wb");
    if (fp) { fwrite(buf, 1, len, fp); fclose(fp); }
}

static void fetch_worker(SkinEntry *e)
{
    char p_skin[96], p_cape[96], p_meta[96];
    snprintf(p_skin, sizeof p_skin, "cache/skins/%s.png", e->key);
    snprintf(p_cape, sizeof p_cape, "cache/skins/%s.cape.png", e->key);
    snprintf(p_meta, sizeof p_meta, "cache/skins/%s.meta", e->key);

    // 1. Check disk cache first
    e->skin_png = read_file_all(p_skin, &e->skin_len);
    if (e->skin_png) {
        e->cape_png = read_file_all(p_cape, &e->cape_len);
        FILE *mf = fopen(p_meta, "r");
        if (mf) { if (fscanf(mf, "slim=%d", &e->is_slim) != 1) e->is_slim = 0; fclose(mf); }
        e->state = 2;
        return;
    }

    // 2. Official Minecraft/Mojang public API: try modern api.minecraftservices.com first, fallback to api.mojang.com!
    char url[512], uuid[64], b64[4096];
    uint8_t *resp = NULL; size_t rlen = 0;
    int got_uuid = 0;
    snprintf(url, sizeof url, "https://api.minecraftservices.com/minecraft/profile/lookup/name/%s", e->name);
    if (mc_http_get(url, &resp, &rlen) && mc_json_str((const char *)resp, "id", uuid, sizeof uuid)) {
        got_uuid = 1;
    }
    free(resp); resp = NULL;
    if (!got_uuid) {
        snprintf(url, sizeof url, "https://api.mojang.com/users/profiles/minecraft/%s", e->name);
        if (mc_http_get(url, &resp, &rlen) && mc_json_str((const char *)resp, "id", uuid, sizeof uuid))
            got_uuid = 1;
        free(resp); resp = NULL;
    }
    if (!got_uuid) { e->state = 4; return; }

    snprintf(url, sizeof url, "https://sessionserver.mojang.com/session/minecraft/profile/%s", uuid);
    if (!mc_http_get(url, &resp, &rlen) || !mc_json_str((const char *)resp, "value", b64, sizeof b64)) {
        free(resp); e->state = 4; return;
    }
    free(resp);

    char *tex_json = mc_b64_decode(b64);
    if (!tex_json) { e->state = 4; return; }
    e->is_slim = (strstr(tex_json, "\"slim\"") != NULL);

    const char *sk_blk = strstr(tex_json, "\"SKIN\"");
    if (sk_blk && mc_json_str(sk_blk, "url", url, sizeof url)) {
        upgrade_http_url(url);
        if (mc_http_get(url, &e->skin_png, &e->skin_len))
            write_file_all(p_skin, e->skin_png, e->skin_len);
    }
    const char *cp_blk = strstr(tex_json, "\"CAPE\"");
    if (cp_blk && mc_json_str(cp_blk, "url", url, sizeof url)) {
        upgrade_http_url(url);
        if (mc_http_get(url, &e->cape_png, &e->cape_len))
            write_file_all(p_cape, e->cape_png, e->cape_len);
    }
    free(tex_json);

    if (e->skin_png) {
        FILE *mf = fopen(p_meta, "w");
        if (mf) { fprintf(mf, "slim=%d\n", e->is_slim); fclose(mf); }
        e->state = 2;
    } else {
        e->state = 4;
    }
}

static void fetch_tramp(void *p) { fetch_worker((SkinEntry *)p); }

static void make_default_skin(void)
{
    Image img = GenImageColor(64, 64, BLANK);
    Color skin = { 188, 138, 106, 255 }, skin_d = { 164, 118, 88, 255 };
    Color hair = { 62, 42, 28, 255 }, shirt = { 46, 132, 168, 255 }, shirt_d = { 34, 108, 142, 255 };
    Color pants = { 64, 72, 128, 255 }, shoe = { 56, 56, 62, 255 };
    ImageDrawRectangle(&img, 0, 8, 32, 8, skin); ImageDrawRectangle(&img, 8, 0, 8, 8, hair); ImageDrawRectangle(&img, 16, 0, 8, 8, skin_d);
    ImageDrawRectangle(&img, 0, 8, 8, 3, hair); ImageDrawRectangle(&img, 8, 8, 8, 2, hair);
    ImageDrawRectangle(&img, 16, 8, 16, 3, hair); ImageDrawRectangle(&img, 24, 8, 8, 8, hair);
    ImageDrawRectangle(&img, 9, 12, 2, 1, WHITE); ImageDrawRectangle(&img, 10, 12, 1, 1, (Color){ 58, 72, 178, 255 });
    ImageDrawRectangle(&img, 13, 12, 2, 1, WHITE); ImageDrawRectangle(&img, 13, 12, 1, 1, (Color){ 58, 72, 178, 255 });
    ImageDrawRectangle(&img, 11, 13, 2, 1, skin_d); ImageDrawRectangle(&img, 10, 14, 4, 1, (Color){ 112, 68, 52, 255 });
    ImageDrawRectangle(&img, 16, 16, 24, 16, shirt); ImageDrawRectangle(&img, 20, 28, 8, 4, shirt_d);
    ImageDrawRectangle(&img, 40, 16, 16, 16, skin); ImageDrawRectangle(&img, 40, 16, 16, 6, shirt);
    ImageDrawRectangle(&img, 32, 48, 16, 16, skin); ImageDrawRectangle(&img, 32, 48, 16, 6, shirt);
    ImageDrawRectangle(&img, 0, 16, 16, 16, pants); ImageDrawRectangle(&img, 0, 30, 16, 2, shoe);
    ImageDrawRectangle(&img, 16, 48, 16, 16, pants); ImageDrawRectangle(&img, 16, 62, 16, 2, shoe);
    default_skin.skin = LoadTextureFromImage(img); SetTextureFilter(default_skin.skin, TEXTURE_FILTER_POINT); UnloadImage(img);
    Image cimg = GenImageColor(64, 32, BLANK);
    ImageDrawRectangle(&cimg, 0, 0, 22, 17, (Color){ 32, 64, 132, 255 });
    ImageDrawRectangle(&cimg, 1, 1, 10, 16, (Color){ 48, 92, 174, 255 });
    ImageDrawRectangle(&cimg, 2, 2, 8, 14, (Color){ 34, 68, 138, 255 });
    ImageDrawRectangle(&cimg, 5, 4, 2, 8, (Color){ 242, 198, 68, 255 });
    ImageDrawRectangle(&cimg, 3, 6, 6, 3, (Color){ 242, 198, 68, 255 });
    ImageDrawRectangle(&cimg, 5, 6, 2, 3, (Color){ 90, 218, 255, 255 });
    default_skin.cape = LoadTextureFromImage(cimg); SetTextureFilter(default_skin.cape, TEXTURE_FILTER_POINT);
    default_skin.has_cape = 1; UnloadImage(cimg);
}

void mc_skin_init(void) { if (!skin_ready) { make_default_skin(); skin_ready = 1; } }

static SkinEntry *find_or_alloc(const char *username) {
    char key[24]; lower_key(username, key);
    for (int i = 0; i < SKIN_CACHE_CAP; i++) if (entries[i].used && !strcmp(entries[i].key, key)) return &entries[i];
    for (int i = 0; i < SKIN_CACHE_CAP; i++) if (!entries[i].used) {
        memset(&entries[i], 0, sizeof entries[i]); entries[i].used = 1;
        snprintf(entries[i].key, 24, "%s", key); snprintf(entries[i].name, 24, "%s", username); return &entries[i];
    }
    return &entries[0];
}

void mc_skin_request(const char *username) {
    if (!valid_mc_name(username)) return;
    SkinEntry *e = find_or_alloc(username);
    // Allow retrying previously failed lookups (state == 4) so transient network issues never lock out a player!
    if (e->state == 0 || e->state == 4) {
        snprintf(e->name, sizeof e->name, "%s", username);
        e->state = 1;
        if (!mc_spawn_detached(fetch_tramp, e)) e->state = 4;
    }
}

static int detect_hat_layer(Image *img) {
    Color f = GetImageColor(*img, 40, 8); int same = 1, vis = 0;
    for (int y = 0; y < 16; y++) for (int x = 32; x < 64; x++) {
        Color c = GetImageColor(*img, x, y);
        if (c.a > 10) vis = 1;
        if (c.r != f.r || c.g != f.g || c.b != f.b || c.a != f.a) same = 0;
    }
    return vis && !(same && f.a == 255);
}

static void upload_entry(SkinEntry *e)
{
    if (e->skin_png) {
        Image img = LoadImageFromMemory(".png", e->skin_png, (int)e->skin_len);
        if (img.data && img.width >= 64) {
            e->gpu.has_hat = detect_hat_layer(&img);
            if (img.height == 32) ImageCrop(&img, (Rectangle){ 0, 0, 64, 32 });
            e->gpu.skin = LoadTextureFromImage(img);
            SetTextureFilter(e->gpu.skin, TEXTURE_FILTER_POINT);
            e->gpu.is_slim = e->is_slim;
            e->gpu.loaded_official = 1;
        }
        UnloadImage(img);
        free(e->skin_png); e->skin_png = NULL;
    }
    if (e->cape_png) {
        Image cimg = LoadImageFromMemory(".png", e->cape_png, (int)e->cape_len);
        if (cimg.data && cimg.width >= 64) {
            e->gpu.cape = LoadTextureFromImage(cimg);
            SetTextureFilter(e->gpu.cape, TEXTURE_FILTER_POINT);
            e->gpu.has_cape = 1;
        }
        UnloadImage(cimg);
        free(e->cape_png); e->cape_png = NULL;
    } else {
        e->gpu.cape = default_skin.cape;
        e->gpu.has_cape = 1;
    }
    e->state = e->gpu.loaded_official ? 3 : 4;
}

void mc_skin_request_blocking(const char *username)
{
    if (!valid_mc_name(username)) return;
    SkinEntry *e = find_or_alloc(username);
    if (e->state == 0) { e->state = 1; fetch_worker(e); }
    if (e->state == 2) upload_entry(e);
}

void mc_skin_poll(void)
{
    for (int i = 0; i < SKIN_CACHE_CAP; i++)
        if (entries[i].used && entries[i].state == 2) upload_entry(&entries[i]);
}

const McSkin *mc_skin_get(const char *username)
{
    if (!valid_mc_name(username)) return &default_skin;
    char key[24]; lower_key(username, key);
    for (int i = 0; i < SKIN_CACHE_CAP; i++) {
        if (entries[i].used && !strcmp(entries[i].key, key)) {
            if (entries[i].state == 3 && entries[i].gpu.loaded_official) return &entries[i].gpu;
            return &default_skin;
        }
    }
    mc_skin_request(username);
    return &default_skin;
}

const char *mc_skin_status(const char *username)
{
    if (!valid_mc_name(username)) return "请输入有效正版 MC ID (3-16位英文/数字/_)";
    char key[24]; lower_key(username, key);
    for (int i = 0; i < SKIN_CACHE_CAP; i++) {
        if (entries[i].used && !strcmp(entries[i].key, key)) {
            if (entries[i].state == 1 || entries[i].state == 2) return "正在连接 Mojang API 拉取皮肤...";
            if (entries[i].state == 3) return entries[i].gpu.is_slim ? "已同步正版皮肤 (Slim 细臂)" : "已同步正版皮肤 (Classic 粗臂)";
            return "未找到或离线，已启用默认方块人皮肤";
        }
    }
    return "待同步";
}

void mc_skin_shutdown(void)
{
    for (int i = 0; i < SKIN_CACHE_CAP; i++) {
        if (entries[i].gpu.loaded_official) UnloadTexture(entries[i].gpu.skin);
        if (entries[i].gpu.has_cape && entries[i].gpu.cape.id != default_skin.cape.id)
            UnloadTexture(entries[i].gpu.cape);
        free(entries[i].skin_png); free(entries[i].cape_png);
    }
    if (skin_ready) { UnloadTexture(default_skin.skin); UnloadTexture(default_skin.cape); skin_ready = 0; }
}
