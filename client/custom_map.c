#include "custom_map.h"
#include "display.h"
#include "font_ui.h"
#include "map.h"
#include "ui_core.h"
#include "raylib.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char  g_toast[160] = { 0 };
static float g_toast_t = 0.0f;

void custom_map_notify(const char *msg)
{
    if (!msg) return;
    snprintf(g_toast, sizeof g_toast, "%s", msg);
    g_toast_t = 3.8f;
}

static int copy_bin_file(const char *src, const char *dst)
{
    FILE *in = fopen(src, "rb");
    if (!in) return 0;
    FILE *out = fopen(dst, "wb");
    if (!out) { fclose(in); return 0; }
    unsigned char buf[8192];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, in)) > 0) fwrite(buf, 1, n, out);
    fclose(in); fclose(out);
    return 1;
}

static void save_custom_registry(const char *code)
{
    // Persist custom map list in assets/maps/custom_maps.txt
    const char *path = "assets/maps/custom_maps.txt";
    FILE *rf = fopen(path, "r");
    if (rf) {
        char line[64];
        while (fgets(line, sizeof line, rf)) {
            line[strcspn(line, "\r\n \t")] = '\0';
            if (!strcmp(line, code)) { fclose(rf); return; }
        }
        fclose(rf);
    }
    FILE *wf = fopen(path, "a");
    if (wf) { fprintf(wf, "%s\n", code); fclose(wf); }
}

static void write_default_txt(const char *dst)
{
    FILE *fp = fopen(dst, "w");
    if (!fp) return;
    fprintf(fp, "@theme sand\n@cell_size 2.00\n@site_a_w 0.00 0.20 -12.00 6.00\n@site_b_w 0.00 0.20 12.00 6.00\n");
    fprintf(fp, "@spawn_t_w -14.00 0.20 0.00\n@spawn_ct_w 14.00 0.20 0.00\n");
    for (int z = 0; z < 40; z++) {
        for (int x = 0; x < 40; x++) fputc((x == 0 || z == 0 || x == 39 || z == 39) ? '#' : '.', fp);
        fputc('\n', fp);
    }
    fclose(fp);
}

int custom_map_import_file(const char *src_path, char *out_code, int cap)
{
    if (!src_path || !src_path[0]) return -1;
    // Extract directory and clean basename without extension
    const char *slash = strrchr(src_path, '/');
    const char *bslash = strrchr(src_path, '\\');
    const char *base = (slash > bslash) ? slash : bslash;
    base = base ? (base + 1) : src_path;

    char dir[384] = { 0 };
    if (base > src_path) {
        size_t dl = (size_t)(base - src_path);
        if (dl >= sizeof dir) dl = sizeof dir - 1;
        memcpy(dir, src_path, dl);
        dir[dl] = '\0';
    }

    char code[24] = { 0 };
    int ci = 0;
    for (const char *p = base; *p && *p != '.' && ci < 22; p++) {
        unsigned char c = (unsigned char)*p;
        code[ci++] = (isalnum(c) || c == '_' || c == '-') ? (char)tolower(c) : '_';
    }
    code[ci] = '\0';
    if (!code[0]) snprintf(code, sizeof code, "custom_map");

    // Check extension (.omcv or .txt) and copy companion file from same directory
    const char *dot = strrchr(base, '.');
    int is_omcv = (dot && (strcmp(dot, ".omcv") == 0 || strcmp(dot, ".OMCV") == 0));
    int is_txt  = (dot && (strcmp(dot, ".txt") == 0 || strcmp(dot, ".TXT") == 0));
    if (!is_omcv && !is_txt) return -1;

    char raw_stem[64] = { 0 };
    size_t sl = dot ? (size_t)(dot - base) : strlen(base);
    if (sl >= sizeof raw_stem) sl = sizeof raw_stem - 1;
    memcpy(raw_stem, base, sl);

    char src_omcv[512], src_txt[512], dst_omcv[160], dst_txt[160];
    snprintf(src_omcv, sizeof src_omcv, "%s%s.omcv", dir, raw_stem);
    snprintf(src_txt,  sizeof src_txt,  "%s%s.txt",  dir, raw_stem);
    snprintf(dst_omcv, sizeof dst_omcv, "assets/maps/%s.omcv", code);
    snprintf(dst_txt,  sizeof dst_txt,  "assets/maps/%s.txt",  code);

    int ok_o = copy_bin_file(src_omcv, dst_omcv);
    int ok_t = copy_bin_file(src_txt, dst_txt);
    if (!ok_o && !ok_t) return -1;
    if (ok_o && !ok_t) write_default_txt(dst_txt);

    int idx = map_register_custom(code);
    if (idx >= 2) save_custom_registry(code);
    if (out_code && cap > 0) snprintf(out_code, (size_t)cap, "%s", code);
    return idx;
}

int custom_map_poll_drop(int *out_map_idx)
{
    if (!IsFileDropped()) return 0;
    FilePathList fl = LoadDroppedFiles();
    int imported_idx = -1;
    char last_code[32] = { 0 };
    for (unsigned int i = 0; i < fl.count; i++) {
        char code[32] = { 0 };
        int idx = custom_map_import_file(fl.paths[i], code, (int)sizeof code);
        if (idx >= 0) { imported_idx = idx; snprintf(last_code, sizeof last_code, "%s", code); }
    }
    UnloadDroppedFiles(fl);
    if (imported_idx >= 0) {
        if (out_map_idx) *out_map_idx = imported_idx;
        char m[128];
        snprintf(m, sizeof m, "已导入自定义地图 [%s]，可在创建房间直接游玩!", last_code);
        custom_map_notify(m);
        return 1;
    }
    custom_map_notify("拖入的文件不是有效的 .omcv / .txt 地图文件");
    return 0;
}

void custom_map_draw_toast(void)
{
    if (g_toast_t <= 0.0f) return;
    g_toast_t -= GetFrameTime();
    int sw = display_w(), fs = ui_fs(18), tw = ui_measure(g_toast, fs);
    float bw = (float)tw + ui_s(48.0f), bh = ui_s(44.0f);
    Rectangle r = { (sw - bw) * 0.5f, ui_s(22.0f), bw, bh };
    ui_panel(r);
    ui_text_shadow(g_toast, (int)(r.x + (bw - tw) * 0.5f), (int)(r.y + (bh - fs) * 0.5f), fs, (Color){ 112, 242, 152, 255 });
}
