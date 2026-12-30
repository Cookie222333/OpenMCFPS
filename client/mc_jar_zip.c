#include "mc_jar.h"
#include "mc_inflate.h"
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | ((uint16_t)p[1] << 8)); }
static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int skip_texture_name(const char *name)
{
    if (!name || !name[0]) return 1;
    if (strncmp(name, "destroy_stage_", 14) == 0) return 1;
    if (strstr(name, "_overlay") || strstr(name, "debug")) return 1;
    return 0;
}

static void extract_16x16(Image *img, unsigned char out[16 * 16 * 4])
{
    ImageFormat(img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    const unsigned char *src = (const unsigned char *)img->data;
    int sw = img->width, sh = img->height;
    int frame_h = (sh >= sw && sw > 0) ? sw : sh; // animated vertical strip -> top square frame
    if (sw <= 0 || frame_h <= 0) { memset(out, 255, 16 * 16 * 4); return; }
    for (int y = 0; y < 16; y++) {
        int sy = (y * frame_h) / 16;
        if (sy >= sh) sy = sh - 1;
        for (int x = 0; x < 16; x++) {
            int sx = (x * sw) / 16;
            if (sx >= sw) sx = sw - 1;
            const unsigned char *p = &src[(sy * sw + sx) * 4];
            unsigned char *d = &out[(y * 16 + x) * 4];
            d[0] = p[0]; d[1] = p[1]; d[2] = p[2]; d[3] = p[3];
        }
    }
}

int mc_jar_load_file(const char *jar_path)
{
    if (!jar_path || !jar_path[0]) return 0;
    FILE *fp = fopen(jar_path, "rb");
    if (!fp) return 0;
    fseek(fp, 0, SEEK_END);
    long fsz = ftell(fp);
    if (fsz < 64) { fclose(fp); return 0; }

    // Locate ZIP End-Of-Central-Directory (EOCD: 0x06054b50)
    long tail_len = fsz < 65560 ? fsz : 65560;
    uint8_t *tail = (uint8_t *)malloc((size_t)tail_len);
    if (!tail) { fclose(fp); return 0; }
    fseek(fp, fsz - tail_len, SEEK_SET);
    if ((long)fread(tail, 1, (size_t)tail_len, fp) != tail_len) { free(tail); fclose(fp); return 0; }

    long eocd = -1;
    for (long i = tail_len - 22; i >= 0; i--) {
        if (tail[i] == 0x50 && tail[i + 1] == 0x4B && tail[i + 2] == 0x05 && tail[i + 3] == 0x06) {
            eocd = i; break;
        }
    }
    if (eocd < 0) { free(tail); fclose(fp); return 0; }
    uint16_t cd_entries = rd16(tail + eocd + 10);
    uint32_t cd_size    = rd32(tail + eocd + 12);
    uint32_t cd_off     = rd32(tail + eocd + 16);
    free(tail);
    if (cd_size == 0 || (long)(cd_off + cd_size) > fsz) { fclose(fp); return 0; }

    uint8_t *cd = (uint8_t *)malloc(cd_size);
    if (!cd) { fclose(fp); return 0; }
    fseek(fp, (long)cd_off, SEEK_SET);
    if (fread(cd, 1, cd_size, fp) != cd_size) { free(cd); fclose(fp); return 0; }

    const char *prefix = "assets/minecraft/textures/block/";
    size_t plen = strlen(prefix);
    int loaded = 0;
    uint32_t pos = 0;
    SetTraceLogLevel(LOG_ERROR);
    for (uint16_t e = 0; e < cd_entries && pos + 46 <= cd_size; e++) {
        if (rd32(cd + pos) != 0x02014b50u) break;
        uint16_t method  = rd16(cd + pos + 10);
        uint32_t comp_sz = rd32(cd + pos + 20);
        uint32_t raw_sz  = rd32(cd + pos + 24);
        uint16_t nlen    = rd16(cd + pos + 28);
        uint16_t xlen    = rd16(cd + pos + 30);
        uint16_t clen    = rd16(cd + pos + 32);
        uint32_t lhoff   = rd32(cd + pos + 42);
        const char *ename = (const char *)(cd + pos + 46);
        pos += (uint32_t)(46 + nlen + xlen + clen);

        if (nlen <= plen + 4 || strncmp(ename, prefix, plen) != 0) continue;
        if (strncmp(ename + nlen - 4, ".png", 4) != 0) continue;
        if (raw_sz == 0 || raw_sz > 256u * 1024u || (method != 0 && method != 8)) continue;

        char bname[64];
        size_t blen = (size_t)nlen - plen - 4;
        if (blen >= sizeof bname) blen = sizeof bname - 1;
        memcpy(bname, ename + plen, blen);
        bname[blen] = '\0';
        if (skip_texture_name(bname)) continue;

        uint8_t lh[30];
        fseek(fp, (long)lhoff, SEEK_SET);
        if (fread(lh, 1, 30, fp) != 30 || rd32(lh) != 0x04034b50u) continue;
        long data_off = (long)lhoff + 30 + rd16(lh + 26) + rd16(lh + 28);
        fseek(fp, data_off, SEEK_SET);

        uint8_t *cbuf = (uint8_t *)malloc(comp_sz);
        if (!cbuf) continue;
        if (fread(cbuf, 1, comp_sz, fp) != comp_sz) { free(cbuf); continue; }

        uint8_t *png = NULL;
        int png_sz = 0;
        if (method == 0) {
            png = cbuf; png_sz = (int)comp_sz; cbuf = NULL;
        } else {
            png = (uint8_t *)malloc(raw_sz + 16);
            if (png) png_sz = mc_inflate_raw(cbuf, comp_sz, png, raw_sz + 16);
            free(cbuf);
        }
        if (png && png_sz > 16) {
            Image img = LoadImageFromMemory(".png", png, png_sz);
            if (img.data && img.width > 0 && img.height > 0) {
                unsigned char tile[16 * 16 * 4];
                extract_16x16(&img, tile);
                UnloadImage(img);
                if (mc_jar_register_rgba(bname, tile, 1) > 0) loaded++;
            }
        }
        free(png);
    }

    SetTraceLogLevel(LOG_INFO);
    free(cd);
    fclose(fp);
    if (loaded > 0) {
        mc_jar_save_path_cfg(jar_path);
        mc_jar_upload_atlas();
    }
    return loaded;
}

int mc_jar_auto_load(void)
{
    // 1. Saved editor/client config
    FILE *fp = fopen("openmcfps_editor.ini", "r");
    if (fp) {
        char line[560];
        while (fgets(line, sizeof line, fp)) {
            if (strncmp(line, "mc_jar=", 7) == 0) {
                char *p = line + 7;
                p[strcspn(p, "\r\n")] = '\0';
                fclose(fp);
                if (p[0] && mc_jar_load_file(p) > 0) return 1;
                fp = NULL;
                break;
            }
        }
        if (fp) fclose(fp);
    }

    // 2. Auto-detect standard local MC client paths via environment variables (zero personal paths hardcoded)
    const char *appdata = getenv("APPDATA");
    const char *home    = getenv("HOME");
    char cand[512];
    if (appdata && appdata[0]) {
        snprintf(cand, sizeof cand, "%s/.minecraft/versions/26.4.1-Fabric 0.20.1/26.4.1-Fabric 0.20.1.jar", appdata);
        if (mc_jar_load_file(cand) > 0) return 1;
    }
    if (home && home[0]) {
        snprintf(cand, sizeof cand, "%s/Library/Application Support/minecraft/versions/26.4.1-Fabric 0.20.1/26.4.1-Fabric 0.20.1.jar", home);
        if (mc_jar_load_file(cand) > 0) return 1;
        snprintf(cand, sizeof cand, "%s/.minecraft/versions/26.4.1-Fabric 0.20.1/26.4.1-Fabric 0.20.1.jar", home);
        if (mc_jar_load_file(cand) > 0) return 1;
    }
    return 0;
}
