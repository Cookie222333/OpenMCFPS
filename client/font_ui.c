#include "font_ui.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static Font ui_font;
static int  has_custom_font = 0;

static int *load_codepoints(const char *path, int *out_count)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;
    uint32_t count = 0;
    if (fread(&count, 4, 1, fp) != 1 || count == 0 || count > 20000) { fclose(fp); return NULL; }
    int *cps = (int *)malloc(sizeof(int) * count);
    if (!cps || fread(cps, 4, count, fp) != count) { free(cps); fclose(fp); return NULL; }
    fclose(fp); *out_count = (int)count; return cps;
}

static int try_load_pair(const char *ttf, const char *cp, int bake_px, int filter)
{
    if (!FileExists(ttf)) return 0;
    int count = 0;
    int *cps = load_codepoints(cp, &count);
    ui_font = LoadFontEx(ttf, bake_px, cps, count);
    free(cps);
    if (ui_font.texture.id > 0 && ui_font.glyphCount > 95) {
        GenTextureMipmaps(&ui_font.texture);
        SetTextureFilter(ui_font.texture, filter);
        has_custom_font = 1;
        return 1;
    }
    return 0;
}

void font_ui_init(void)
{
    if (has_custom_font) return;
    const char *prefixes[] = { "assets/fonts/", "../assets/fonts/", "../../assets/fonts/" };
    char ttf[180], cp[180];
    // Prefer modern high-res crisp Noto Sans SC subset; fallback to legacy pixel font if absent
    for (int i = 0; i < 3; i++) {
        snprintf(ttf, sizeof ttf, "%sopenmcfps_zh.ttf", prefixes[i]);
        snprintf(cp,  sizeof cp,  "%scodepoints.bin",  prefixes[i]);
        if (try_load_pair(ttf, cp, 40, TEXTURE_FILTER_TRILINEAR)) return;
    }
    for (int i = 0; i < 3; i++) {
        snprintf(ttf, sizeof ttf, "%sark_pixel_zh.ttf", prefixes[i]);
        snprintf(cp,  sizeof cp,  "%scodepoints.bin",   prefixes[i]);
        if (try_load_pair(ttf, cp, 24, TEXTURE_FILTER_POINT)) return;
    }
}

void font_ui_shutdown(void)
{
    if (!has_custom_font) return;
    UnloadFont(ui_font);
    has_custom_font = 0;
}

static float spacing_for(int sz)
{
    return sz >= 32 ? 1.4f : (sz >= 18 ? 0.8f : 0.4f);
}

void ui_text(const char *text, int x, int y, int size, Color color)
{
    if (!text || !text[0]) return;
    int sz = size < 10 ? 10 : size;
    if (has_custom_font)
        DrawTextEx(ui_font, text, (Vector2){ (float)x, (float)y }, (float)sz, spacing_for(sz), color);
    else
        DrawText(text, x, y, sz, color);
}

void ui_text_shadow(const char *text, int x, int y, int size, Color color)
{
    if (!text || !text[0]) return;
    int sz = size < 10 ? 10 : size;
    int off = sz >= 40 ? 3 : (sz >= 20 ? 2 : 1);
    Color sh = { 16, 16, 22, (unsigned char)(color.a > 195 ? 195 : color.a) };
    ui_text(text, x + off, y + off, sz, sh);
    ui_text(text, x, y, sz, color);
}

int ui_measure(const char *text, int size)
{
    if (!text || !text[0]) return 0;
    int sz = size < 10 ? 10 : size;
    if (has_custom_font)
        return (int)(MeasureTextEx(ui_font, text, (float)sz, spacing_for(sz)).x + 0.5f);
    return MeasureText(text, sz);
}
