#include "editor_proj.h"
#include "font_ui.h"
#include "mc_jar.h"
#include "ui_core.h"
#include "raylib.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PROJ_FILE "editor_projects.ini"

static void save_list(const EdProjectHub *h)
{
    FILE *fp = fopen(PROJ_FILE, "w");
    if (!fp) return;
    for (int i = 0; i < h->count; i++) {
        const EdProjectItem *it = &h->items[i];
        fprintf(fp, "%s|%s|%d|%d|%d|%d\n", it->code, it->omcv_path, it->sx, it->sy, it->sz, it->theme);
    }
    fclose(fp);
}

static void load_list(EdProjectHub *h)
{
    h->count = 0;
    FILE *fp = fopen(PROJ_FILE, "r");
    if (!fp) return;
    char line[384];
    while (fgets(line, sizeof line, fp) && h->count < ED_PROJ_MAX) {
        line[strcspn(line, "\r\n")] = '\0';
        EdProjectItem it; memset(&it, 0, sizeof it);
        char *p1 = strchr(line, '|'); if (!p1) continue; *p1++ = '\0';
        char *p2 = strchr(p1, '|');   if (!p2) continue; *p2++ = '\0';
        snprintf(it.code, sizeof it.code, "%s", line);
        snprintf(it.omcv_path, sizeof it.omcv_path, "%s", p1);
        if (sscanf(p2, "%d|%d|%d|%d", &it.sx, &it.sy, &it.sz, &it.theme) == 4 && it.code[0])
            h->items[h->count++] = it;
    }
    fclose(fp);
}

void ed_proj_init(EdProjectHub *h)
{
    memset(h, 0, sizeof *h);
    snprintf(h->new_name, sizeof h->new_name, "my_map_1");
    h->size_preset = 1;
    h->open_req = -1;
    load_list(h);
}

void ed_proj_record(EdProjectHub *h, const char *code, const char *omcv_path, int sx, int sy, int sz, int theme)
{
    if (!h || !code || !code[0]) return;
    int found = -1;
    for (int i = 0; i < h->count; i++) if (!strcmp(h->items[i].code, code)) { found = i; break; }
    EdProjectItem it; memset(&it, 0, sizeof it);
    snprintf(it.code, sizeof it.code, "%s", code);
    snprintf(it.omcv_path, sizeof it.omcv_path, "%s", (omcv_path && omcv_path[0]) ? omcv_path : "");
    it.sx = sx; it.sy = sy; it.sz = sz; it.theme = theme;
    if (found >= 0) {
        for (int i = found; i > 0; i--) h->items[i] = h->items[i - 1];
        h->items[0] = it;
    } else {
        int lim = h->count < ED_PROJ_MAX ? h->count : ED_PROJ_MAX - 1;
        for (int i = lim; i > 0; i--) h->items[i] = h->items[i - 1];
        h->items[0] = it;
        if (h->count < ED_PROJ_MAX) h->count++;
    }
    save_list(h);
}

static void handle_name_input(EdProjectHub *h)
{
    if (!h->name_focus) return;
    int ch = GetCharPressed();
    while (ch > 0) {
        size_t len = strlen(h->new_name);
        if ((isalnum(ch) || ch == '_' || ch == '-') && len + 1 < sizeof h->new_name - 4) {
            h->new_name[len] = (char)tolower(ch);
            h->new_name[len + 1] = '\0';
        }
        ch = GetCharPressed();
    }
    if (IsKeyPressed(KEY_BACKSPACE)) {
        size_t len = strlen(h->new_name);
        if (len > 0) h->new_name[len - 1] = '\0';
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_ESCAPE)) h->name_focus = 0;
}

void ed_proj_draw(EdProjectHub *h)
{
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    handle_name_input(h);
    ui_core_begin_frame();
    DrawRectangleGradientV(0, 0, sw, sh, (Color){ 18, 24, 38, 255 }, (Color){ 10, 14, 24, 255 });

    // Header
    ui_panel((Rectangle){ 24, 18, (float)(sw - 48), 64 });
    ui_text_shadow("OpenMCFPS 开发者地图制作工具 · 项目管理中心", 44, 36, 24, GOLD);
    char mcs[96]; snprintf(mcs, sizeof mcs, "MC方块库: %d种 (JAR:%d)", mc_jar_block_count() - 1, mc_jar_loaded_from_jar());
    ui_text(mcs, sw - 460, 42, 16, mc_jar_loaded_from_jar() > 0 ? (Color){ 116, 240, 152, 255 } : (Color){ 244, 198, 108, 255 });
    if (ui_button((Rectangle){ (float)sw - 140, 28, 100, 44 }, "退出[ESC]", (Color){ 224, 84, 78, 255 })) h->quit_req = 1;

    float py = 102.0f, ph = (float)sh - 130.0f;
    float lw = 480.0f, rx = 24.0f + lw + 20.0f, rw = (float)sw - rx - 24.0f;

    // Left: Create New Map Project
    ui_panel((Rectangle){ 24, py, lw, ph });
    ui_text_shadow("新建地图项目", 48, (int)py + 22, 22, (Color){ 112, 232, 164, 255 });
    ui_text("地图代号 (英文/数字/下划线):", 48, (int)py + 66, 16, (Color){ 214, 224, 238, 255 });
    Rectangle nbox = { 48, py + 94, lw - 48, 44 };
    DrawRectangleRounded(nbox, 0.16f, 4, (Color){ 20, 26, 36, 245 });
    DrawRectangleRoundedLinesEx(nbox, 0.16f, 4, 2.0f, h->name_focus ? (Color){ 108, 204, 255, 255 } : (Color){ 96, 106, 122, 255 });
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) h->name_focus = CheckCollisionPointRec(GetMousePosition(), nbox);
    char ndisp[48]; snprintf(ndisp, sizeof ndisp, "%s%s", h->new_name[0] ? h->new_name : "输入地图名...", h->name_focus ? "_" : "");
    ui_text(ndisp, (int)nbox.x + 14, (int)nbox.y + 12, 18, h->new_name[0] ? WHITE : GRAY);

    static const char *SIZES[3] = { "小型平地 (48×24×48)", "标准平地 (64×28×64)", "大型平地 (96×32×96)" };
    if (ui_button((Rectangle){ 48, py + 158, lw - 48, 46 }, TextFormat("地图尺寸:  %s", SIZES[h->size_preset % 3]), (Color){ 90, 162, 232, 255 }))
        h->size_preset = (h->size_preset + 1) % 3;

    static const char *THMS[4] = { "沙漠晴空 (Sand)", "暮色都市 (Mirage)", "冰原极光 (Ice)", "现代竞技场 (Arena)" };
    if (ui_button((Rectangle){ 48, py + 218, lw - 48, 46 }, TextFormat("环境主题:  %s", THMS[h->theme_idx % 4]), (Color){ 238, 186, 78, 255 }))
        h->theme_idx = (h->theme_idx + 1) % 4;

    if (ui_button((Rectangle){ 48, py + 286, lw - 48, 54 }, "创建新项目并开始制作", (Color){ 72, 212, 132, 255 }))
        h->create_req = 1;

    if (ui_button((Rectangle){ 48, py + 356, lw - 48, 48 }, "导入已有 .omcv 地图文件继续编辑", (Color){ 152, 136, 238, 255 }))
        h->import_req = 1;

    ui_text("提示: 也可直接将 .omcv 文件拖入此窗口打开", 48, (int)(py + 420), 15, (Color){ 162, 214, 198, 235 });
    ui_text("导出路径: exports/<地图名>/ (含OMCV+TXT+JSON)", 48, (int)(py + 448), 14, (Color){ 168, 180, 198, 220 });
    ui_text("导出后直接拖进游戏窗口即可开房联机游玩!", 48, (int)(py + 474), 14, (Color){ 246, 216, 128, 235 });

    // Right: Recent Developed Maps History
    ui_panel((Rectangle){ rx, py, rw, ph });
    ui_text_shadow(TextFormat("最近开发的地图项目 (%d)", h->count), (int)rx + 24, (int)py + 22, 22, (Color){ 126, 206, 255, 255 });
    if (h->count == 0) {
        ui_text("暂无开发过的地图记录", (int)rx + 28, (int)py + 88, 19, (Color){ 174, 186, 204, 220 });
        ui_text("请在左侧「新建地图项目」创建你的第一张原创地图，或导入已有 .omcv 文件。", (int)rx + 28, (int)py + 122, 15, (Color){ 142, 154, 174, 210 });
    } else {
        int max_vis = (int)((ph - 84.0f) / 62.0f);
        if (max_vis > h->count) max_vis = h->count;
        for (int i = 0; i < max_vis; i++) {
            const EdProjectItem *it = &h->items[i];
            float iy = py + 66.0f + i * 62.0f;
            DrawRectangleRounded((Rectangle){ rx + 20, iy, rw - 40, 54 }, 0.14f, 4, (Color){ 24, 30, 42, 225 });
            ui_text_shadow(it->code, (int)rx + 36, (int)iy + 8, 19, WHITE);
            ui_text(TextFormat("%dx%dx%d  ·  %s", it->sx, it->sy, it->sz, it->omcv_path[0] ? it->omcv_path : "exports/"),
                    (int)rx + 36, (int)iy + 32, 13, (Color){ 166, 182, 204, 225 });
            if (ui_button((Rectangle){ rx + rw - 210, iy + 8, 100, 38 }, "打开编辑", (Color){ 72, 198, 132, 255 }))
                h->open_req = i;
            if (ui_button((Rectangle){ rx + rw - 102, iy + 8, 72, 38 }, "移除", (Color){ 210, 82, 76, 255 })) {
                for (int k = i; k < h->count - 1; k++) h->items[k] = h->items[k + 1];
                h->count--; save_list(h); break;
            }
        }
    }
}
