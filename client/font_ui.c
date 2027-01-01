#include "font_ui.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static Font ui_font;
static int  has_custom_font = 0;

static uint32_t read_u32_le(const unsigned char bytes[4])
{
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24);
}

static int *load_codepoints(const char *path, int *out_count)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;
    unsigned char bytes[4];
    if (fread(bytes, 1, 4, fp) != 4) { fclose(fp); return NULL; }
    uint32_t count = read_u32_le(bytes);
    if (count == 0 || count > 20000) { fclose(fp); return NULL; }
    int *cps = (int *)malloc(sizeof(int) * count);
    if (!cps) { fclose(fp); return NULL; }
    for (uint32_t i = 0; i < count; i++) {
        if (fread(bytes, 1, 4, fp) != 4) { free(cps); fclose(fp); return NULL; }
        uint32_t cp = read_u32_le(bytes);
        if (cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff)) {
            free(cps); fclose(fp); return NULL;
        }
        cps[i] = (int)cp;
    }
    fclose(fp); *out_count = (int)count; return cps;
}

static int try_load_pair(const char *ttf, const char *cp, int bake_px, int filter)
{
    if (!FileExists(ttf)) return 0;
    int count = 0;
    int *cps = load_codepoints(cp, &count);
    // A missing character list makes raylib load only its ASCII defaults.
    if (!cps) {
        TraceLog(LOG_WARNING, "UI FONT: Cannot read character list: %s", cp);
        return 0;
    }
    Font font = LoadFontEx(ttf, bake_px, cps, count);
    free(cps);
    int index = (font.glyphs && font.recs) ? GetGlyphIndex(font, 0x4e2d) : 0;
    if (font.texture.id > 0 && font.texture.id != GetFontDefault().texture.id &&
        font.glyphCount > 95 && font.glyphs && font.recs &&
        font.glyphs[index].value == 0x4e2d && font.recs[index].width > 0) {
        ui_font = font;
        GenTextureMipmaps(&ui_font.texture);
        SetTextureFilter(ui_font.texture, filter);
        has_custom_font = 1;
        return 1;
    }
    if (font.texture.id != GetFontDefault().texture.id && font.glyphs) UnloadFont(font);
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
    TraceLog(LOG_WARNING, "UI FONT: Chinese font unavailable; check assets/fonts");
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
