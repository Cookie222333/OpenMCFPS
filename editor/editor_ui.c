#include "editor_ui.h"
#include "mc_jar.h"
#include "voxel_col.h"
#include "ui_core.h"
#include "font_ui.h"
#include "raylib.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

const char *ed_shape_name(int shape)
{
    static const char *SN[VSHAPE_COUNT] = {
        "整块", "下半砖", "上半砖", "栏杆", "楼梯(北)", "楼梯(南)", "楼梯(东)", "楼梯(西)", "薄片", "装饰(无碰)"
    };
    return (shape >= 0 && shape < VSHAPE_COUNT) ? SN[shape] : "整块";
}

void ed_ui_init(EditorUiState *ui)
{
    memset(ui, 0, sizeof *ui);
    static const int DEF_HB[9] = { 1, 10, 13, 14, 23, 24, 29, 30, 31 };
    for (int i = 0; i < 9; i++) ui->hotbar[i] = DEF_HB[i];
    ui->sel_mat = ui->hotbar[0];
}

void ed_ui_select_slot(EditorUiState *ui, int slot)
{
    if (slot < 0) slot = 0; if (slot > 9) slot = 9;
    ui->hotbar_slot = slot;
    if (slot == 9) {
        ui->mode = ED_MODE_SELECT;
        ed_ui_toast(ui, "已切换第10格: 选区工具 (左键Pos1 · 右键Pos2 · F填充/H墙体/X清空)");
    } else {
        ui->sel_mat = ui->hotbar[slot];
        if (ui->mode == ED_MODE_SELECT) ui->mode = ED_MODE_BLOCK;
    }
}

void ed_ui_toast(EditorUiState *ui, const char *msg)
{
    if (!ui || !msg) return;
    snprintf(ui->toast_msg, sizeof ui->toast_msg, "%s", msg);
    ui->toast_t = 3.0f;
}

static int str_icontains(const char *hay, const char *ndl)
{
    if (!ndl || !ndl[0]) return 1;
    size_t nl = strlen(ndl);
    for (const char *p = hay; *p; p++) {
        size_t i = 0;
        while (i < nl && p[i] && tolower((unsigned char)p[i]) == tolower((unsigned char)ndl[i])) i++;
        if (i == nl) return 1;
    }
    return 0;
}

void ed_ui_handle_text_input(EditorUiState *ui)
{
    if (!ui->cursor_mode || !ui->search_focus) return;
    int ch = GetCharPressed();
    while (ch > 0) {
        size_t len = strlen(ui->search);
        if (ch >= 32 && ch < 127 && len + 1 < sizeof ui->search) {
            ui->search[len] = (char)ch; ui->search[len + 1] = '\0'; ui->page = 0;
        }
        ch = GetCharPressed();
    }
    if (IsKeyPressed(KEY_BACKSPACE)) {
        size_t len = strlen(ui->search);
        if (len > 0) { ui->search[len - 1] = '\0'; ui->page = 0; }
    }
    if (IsKeyPressed(KEY_ENTER)) ui->search_focus = 0;
}

static void draw_tile_icon(int id, Rectangle dst)
{
    Texture2D atl = mc_jar_atlas();
    DrawRectangleRec(dst, (Color){ 28, 32, 40, 230 });
    if (atl.id > 0 && id > 0 && id < mc_jar_block_count())
        DrawTexturePro(atl, mc_jar_tile_src(id), dst, (Vector2){ 0, 0 }, 0.0f, WHITE);
}

static void draw_wand_icon(Rectangle dst)
{
    DrawRectangleRec(dst, (Color){ 42, 34, 24, 240 });
    // Golden WorldEdit selection wand + dashed selection box silhouette
    DrawRectangleLinesEx((Rectangle){ dst.x + 6, dst.y + 6, dst.width - 12, dst.height - 12 }, 1.5f, (Color){ 255, 214, 72, 220 });
    DrawLineEx((Vector2){ dst.x + 11, dst.y + dst.height - 10 }, (Vector2){ dst.x + dst.width - 13, dst.y + 12 }, 4.0f, (Color){ 166, 112, 62, 255 });
    DrawRectangle((int)(dst.x + dst.width - 21), (int)(dst.y + 8), 12, 8, (Color){ 255, 212, 62, 255 });
    DrawRectangle((int)(dst.x + dst.width - 15), (int)(dst.y + 14), 7, 7, (Color){ 238, 178, 42, 255 });
    ui_text_shadow("选区", (int)dst.x + 10, (int)(dst.y + dst.height - 16), 12, (Color){ 255, 234, 128, 255 });
}

static void draw_block_browser(EditorUiState *ui, int sw, int sh)
{
    float pw = 790.0f, ph = 420.0f;
    float px = (sw - pw) * 0.5f - 110.0f; if (px < 16.0f) px = 16.0f;
    float py = (sh - ph) * 0.5f - 16.0f;
    ui_panel((Rectangle){ px, py, pw, ph });
    for (int c = 0; c < MC_CAT_COUNT; c++) {
        Color acc = (ui->cat_filter == c) ? (Color){ 242, 194, 82, 255 } : (Color){ 95, 108, 128, 255 };
        if (ui_button((Rectangle){ px + 12 + c * 95, py + 12, 91, 32 }, mc_jar_cat_name(c), acc)) { ui->cat_filter = c; ui->page = 0; }
    }
    Rectangle sbox = { px + 12, py + 52, 420, 34 };
    DrawRectangleRounded(sbox, 0.2f, 4, (Color){ 22, 26, 34, 240 });
    DrawRectangleRoundedLinesEx(sbox, 0.2f, 4, 2.0f, ui->search_focus ? (Color){ 110, 200, 255, 255 } : (Color){ 96, 104, 118, 255 });
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ui->search_focus = CheckCollisionPointRec(GetMousePosition(), sbox);
    char sdisp[80];
    snprintf(sdisp, sizeof sdisp, "%s%s", ui->search[0] ? ui->search : "点击搜索 MC 方块 (oak / brick / glass)...", ui->search_focus ? "_" : "");
    ui_text(sdisp, (int)sbox.x + 10, (int)sbox.y + 8, 15, ui->search[0] ? WHITE : (Color){ 148, 156, 172, 255 });
    if (ui_button((Rectangle){ px + 440, py + 52, 68, 34 }, "清空", (Color){ 180, 96, 90, 255 })) { ui->search[0] = '\0'; ui->page = 0; }

    static int match[MC_MAX_BLOCKS];
    int mcnt = 0, total = mc_jar_block_count();
    for (int id = 1; id < total; id++) {
        const McBlockInfo *bi = mc_jar_info(id);
        if (ui->cat_filter != MC_CAT_ALL && bi->cat != ui->cat_filter) continue;
        if (!str_icontains(bi->name, ui->search)) continue;
        match[mcnt++] = id;
    }
    int per_page = 60, max_page = (mcnt > 0) ? ((mcnt - 1) / per_page) : 0;
    if (ui->page > max_page) ui->page = max_page; if (ui->page < 0) ui->page = 0;
    float wheel = GetMouseWheelMove();
    if (wheel != 0.0f && CheckCollisionPointRec(GetMousePosition(), (Rectangle){ px, py, pw, ph })) {
        ui->page += (wheel < 0 ? 1 : -1);
        if (ui->page < 0) ui->page = 0; if (ui->page > max_page) ui->page = max_page;
    }
    if (ui_button((Rectangle){ px + 520, py + 52, 74, 34 }, "上一页", (Color){ 90, 146, 210, 255 }) && ui->page > 0) ui->page--;
    char pg[48]; snprintf(pg, sizeof pg, "%d/%d (%d)", ui->page + 1, max_page + 1, mcnt);
    ui_text(pg, (int)(px + 602), (int)(py + 60), 15, (Color){ 232, 224, 198, 255 });
    if (ui_button((Rectangle){ px + 704, py + 52, 74, 34 }, "下一页", (Color){ 90, 146, 210, 255 }) && ui->page < max_page) ui->page++;

    int hover_id = 0, start = ui->page * per_page;
    for (int i = 0; i < per_page && start + i < mcnt; i++) {
        int id = match[start + i], r = i / 12, c = i % 12;
        Rectangle cell = { px + 14 + c * 64, py + 96 + r * 58, 52, 52 };
        draw_tile_icon(id, cell);
        int hov = CheckCollisionPointRec(GetMousePosition(), cell);
        if (hov) hover_id = id;
        DrawRectangleLinesEx(cell, (ui->sel_mat == id || hov) ? 3.0f : 1.0f,
                             (ui->sel_mat == id) ? (Color){ 255, 224, 86, 255 } : (hov ? (Color){ 120, 212, 255, 255 } : (Color){ 72, 78, 92, 220 }));
        if (hov && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            int dst_slot = (ui->hotbar_slot >= 9) ? 0 : ui->hotbar_slot;
            ui->hotbar[dst_slot] = id;
            ed_ui_select_slot(ui, dst_slot);
        }
    }
    int show_id = hover_id ? hover_id : ui->sel_mat;
    char foot[128];
    snprintf(foot, sizeof foot, "方块 #%d: minecraft:%s  |  点击放入快捷格 · [Tab/ESC] 返回飞行", show_id, mc_jar_info(show_id)->name);
    ui_text(foot, (int)(px + 14), (int)(py + ph - 26), 15, (Color){ 242, 232, 192, 255 });
}

static void draw_pause_and_help(EditorUiState *ui, int sw, int sh)
{
    if (ui->show_help) {
        float hw = 600.0f, hh = 360.0f, hx = (sw - hw) * 0.5f, hy = (sh - hh) * 0.5f;
        ui_panel((Rectangle){ hx, hy, hw, hh });
        ui_text_shadow("开发者地图工具 · 快捷键总览 [F1 关闭]", (int)hx + 22, (int)hy + 18, 21, GOLD);
        static const char *HL[10] = {
            "WASD / Space / Shift / Ctrl  : 自由飞行 / 上升 / 下降 / 3倍速疾飞",
            "数字键 [1-9] / 滚轮          : 切换快捷方块 (自动回到方块模式)",
            "数字键 [0] (物品栏第10格)     : 选区工具 (左键Pos1 / 右键Pos2)",
            "Alt 键                       : 循环切换 T出生 / CT出生 / A包点 / B包点 / 方块",
            "左键 / 右键 / 中键           : 破坏或删点 / 放置或加点 / 吸取方块材质",
            "F / H / X                    : 选区实心填充 / 空心墙体 / 清空选区",
            "Tab / E                      : 打开或关闭全 MC 26.4.1 方块浏览器",
            "R                            : 循环切换 10 种方块形状 (半砖/楼梯/栏杆/装饰)",
            "Ctrl+Z / Ctrl+Y              : 32 步撤销 / 重做",
            "Ctrl+S / Ctrl+E / F11 / ESC  : 保存 / 导出地图包 / 全屏 / 暂停与退出"
        };
        for (int i = 0; i < 10; i++)
            ui_text(HL[i], (int)hx + 24, (int)hy + 56 + i * 27, 15, (i == 2 || i == 3) ? (Color){ 255, 226, 118, 255 } : WHITE);
        return;
    }
    if (!ui->pause_menu) return;
    DrawRectangle(0, 0, sw, sh, (Color){ 8, 12, 20, 175 });
    float pw = 420.0f, ph = 412.0f, px = (sw - pw) * 0.5f, py = (sh - ph) * 0.5f;
    ui_panel((Rectangle){ px, py, pw, ph });
    ui_text_shadow("地图编辑器菜单 [ESC]", (int)px + 108, (int)py + 22, 22, GOLD);
    float bx = px + 34.0f, bw = pw - 68.0f, bh = 46.0f, gap = 12.0f, y0 = py + 68.0f;
    if (ui_button((Rectangle){ bx, y0 + 0*(bh+gap), bw, bh }, "继续编辑 [ESC]", (Color){ 72, 212, 132, 255 })) ui->action = ED_ACT_RESUME;
    if (ui_button((Rectangle){ bx, y0 + 1*(bh+gap), bw, bh }, "返回项目管理首页 (新建/历史)", (Color){ 152, 126, 236, 255 })) { ui->action = ED_ACT_PROJECT_HUB; ui->pause_menu = 0; }
    if (ui_button((Rectangle){ bx, y0 + 2*(bh+gap), bw, bh }, "保存并退出", (Color){ 86, 176, 245, 255 })) ui->action = ED_ACT_SAVE_QUIT;
    if (ui_button((Rectangle){ bx, y0 + 3*(bh+gap), bw, bh }, "导出完整地图包 [Ctrl+E]", (Color){ 72, 198, 222, 255 })) { ui->action = ED_ACT_EXPORT; ui->pause_menu = 0; }
    if (ui_button((Rectangle){ bx, y0 + 4*(bh+gap), bw, bh }, "查看快捷键一览 [F1]", (Color){ 238, 188, 76, 255 })) { ui->show_help = 1; ui->pause_menu = 0; }
    if (ui_button((Rectangle){ bx, y0 + 5*(bh+gap), bw, bh }, "直接退出编辑器", (Color){ 232, 84, 76, 255 })) ui->action = ED_ACT_QUIT;
}

void ed_ui_draw(EditorUiState *ui, const EditorMap *em, const EdUndoStack *undo,
                float cx, float cy, float cz, const EdRayHit *hit)
{
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    ui_core_begin_frame();

    ui_panel((Rectangle){ 10, 8, (float)(sw - 20), 54 });
    char title[128];
    snprintf(title, sizeof title, "OpenMCFPS 开发者地图工具 | %s%s", em->loaded ? em->code : "无地图", em->dirty ? " *" : "");
    ui_text_shadow(title, 22, 24, 19, (Color){ 246, 224, 154, 255 });

    float bx = (float)sw - 860.0f; if (bx < 290.0f) bx = 290.0f;
    if (ui_button((Rectangle){ bx, 15, 118, 40 }, "项目首页", (Color){ 152, 124, 232, 255 })) ui->action = ED_ACT_PROJECT_HUB;

    static const char *MN[6] = { "方块", "选区[0]", "T出生", "CT出生", "A包点", "B包点" };
    static const Color MC[6] = {
        {104,205,126,255}, {238,204,76,255}, {232,88,78,255}, {84,164,242,255}, {245,154,66,255}, {245,216,78,255}
    };
    for (int m = 0; m < 6; m++) {
        Color acc = (ui->mode == m) ? MC[m] : (Color){ 98, 106, 120, 255 };
        if (ui_button((Rectangle){ bx + 126 + m * 68, 15, 64, 40 }, MN[m], acc)) {
            ui->mode = m;
            if (m == ED_MODE_SELECT) ui->hotbar_slot = 9;
        }
    }
    if (ui_button((Rectangle){ (float)sw - 318, 15, 76, 40 }, "加载JAR", (Color){ 216, 162, 74, 255 })) ui->action = ED_ACT_LOAD_JAR;
    if (ui_button((Rectangle){ (float)sw - 238, 15, 66, 40 }, "保存", (Color){ 88, 206, 122, 255 })) ui->action = ED_ACT_SAVE;
    if (ui_button((Rectangle){ (float)sw - 168, 15, 74, 40 }, "导出包", (Color){ 72, 194, 220, 255 })) ui->action = ED_ACT_EXPORT;
    if (ui_button((Rectangle){ (float)sw - 90, 15, 76, 40 }, "键位F1", (Color){ 166, 146, 232, 255 })) ui->show_help = !ui->show_help;

    float rx = (float)sw - 284.0f;
    ui_panel((Rectangle){ rx, 70, 274, 344 });
    char buf[128];
    snprintf(buf, sizeof buf, "MC方块库: %d种 (JAR:%d)", mc_jar_block_count() - 1, mc_jar_loaded_from_jar());
    ui_text(buf, (int)rx + 12, 82, 15, mc_jar_loaded_from_jar() > 0 ? (Color){ 126, 240, 152, 255 } : (Color){ 244, 196, 108, 255 });
    snprintf(buf, sizeof buf, "相机: %.1f, %.1f, %.1f", cx, cy, cz);
    ui_text(buf, (int)rx + 12, 104, 15, (Color){ 224, 232, 242, 255 });
    if (hit && hit->hit) {
        uint16_t hv = ed_get(em, hit->vx, hit->vy, hit->vz);
        snprintf(buf, sizeof buf, "目标(%d,%d,%d): %s", hit->vx, hit->vy, hit->vz, mc_jar_info(VCELL_MAT(hv))->name);
    } else snprintf(buf, sizeof buf, "目标: 无");
    ui_text(buf, (int)rx + 12, 124, 14, (Color){ 184, 220, 250, 255 });
    snprintf(buf, sizeof buf, "形状[R]: %s | 撤销:%d", ed_shape_name(ui->sel_shape), undo ? undo->count : 0);
    ui_text(buf, (int)rx + 12, 144, 15, (Color){ 242, 214, 132, 255 });
    snprintf(buf, sizeof buf, "选区[0]: P1%s P2%s", ui->has_pos1 ? "[已定]" : "[空]", ui->has_pos2 ? "[已定]" : "[空]");
    ui_text(buf, (int)rx + 12, 168, 14, (Color){ 238, 216, 120, 255 });
    if (ui_button((Rectangle){ rx + 12, 188, 60, 30 }, "填充F", (Color){ 96, 196, 124, 255 })) ui->action = ED_ACT_FILL_SOLID;
    if (ui_button((Rectangle){ rx + 76, 188, 60, 30 }, "墙体H", (Color){ 116, 178, 236, 255 })) ui->action = ED_ACT_FILL_WALLS;
    if (ui_button((Rectangle){ rx + 140, 188, 60, 30 }, "清空X", (Color){ 214, 96, 86, 255 })) ui->action = ED_ACT_FILL_CLEAR;
    if (ui_button((Rectangle){ rx + 204, 188, 58, 30 }, "撤销Z", (Color){ 214, 168, 78, 255 })) ui->action = ED_ACT_UNDO;

    snprintf(buf, sizeof buf, "T出生: %d/%d   CT出生: %d/%d", em->spawn_t_n, ED_MAX_SPAWNS, em->spawn_ct_n, ED_MAX_SPAWNS);
    ui_text(buf, (int)rx + 12, 228, 15, (Color){ 232, 236, 244, 255 });
    snprintf(buf, sizeof buf, "A包点: %s   B包点: %s", em->has_site_a ? "已设" : "未设", em->has_site_b ? "已设" : "未设");
    ui_text(buf, (int)rx + 12, 250, 15, (Color){ 246, 206, 118, 255 });
    if (ui_button((Rectangle){ rx + 12, 274, 58, 30 }, "飞T", (Color){ 230, 90, 78, 255 })) ui->action = ED_ACT_TP_T;
    if (ui_button((Rectangle){ rx + 74, 274, 62, 30 }, "飞CT", (Color){ 84, 164, 242, 255 })) ui->action = ED_ACT_TP_CT;
    if (ui_button((Rectangle){ rx + 140, 274, 58, 30 }, "飞A", (Color){ 245, 154, 66, 255 })) ui->action = ED_ACT_TP_A;
    if (ui_button((Rectangle){ rx + 202, 274, 58, 30 }, "飞B", (Color){ 245, 216, 78, 255 })) ui->action = ED_ACT_TP_B;
    if (ui_button((Rectangle){ rx + 12, 310, 248, 32 }, "清空当前点位 ([Alt]切T/CT/A/B)", (Color){ 196, 86, 78, 255 }))
        ui->action = ED_ACT_CLEAR_CUR_MARKERS;
    ui_text("[Alt]切T/CT/A/B  [0]选区工具  [ESC]退出", (int)rx + 12, 352, 13, (Color){ 255, 224, 128, 255 });
    ui_text("[Tab]方块库  [F1]快捷键  [Ctrl+E]导出", (int)rx + 12, 372, 13, (Color){ 176, 188, 206, 255 });
    ui_text("WASD飞 Space升 Shift降 Ctrl疾飞", (int)rx + 12, 392, 13, (Color){ 146, 214, 178, 255 });

    if (ui->cursor_mode && !ui->pause_menu && !ui->show_help) draw_block_browser(ui, sw, sh);
    else if (!ui->cursor_mode && !ui->pause_menu && !ui->show_help) {
        int mx = sw / 2, my = sh / 2;
        DrawRectangle(mx - 8, my - 1, 16, 2, (Color){ 255, 255, 255, 225 });
        DrawRectangle(mx - 1, my - 8, 2, 16, (Color){ 255, 255, 255, 225 });
    }

    // Bottom 10-slot creative hotbar (slots 1..9 = MC blocks, slot 10 [0] = Selection Wand!)
    float hw = 592.0f, hh = 76.0f, hx = (sw - hw) * 0.5f, hy = (float)sh - hh - 10.0f;
    ui_panel((Rectangle){ hx, hy, hw, hh });
    for (int i = 0; i < 10; i++) {
        Rectangle sl = { hx + 12 + i * 57, hy + 10, 48, 48 };
        if (i < 9) draw_tile_icon(ui->hotbar[i], sl);
        else draw_wand_icon(sl);
        int sel = (ui->hotbar_slot == i);
        DrawRectangleLinesEx(sl, sel ? 3.0f : 1.0f, sel ? (Color){ 255, 230, 92, 255 } : (Color){ 88, 94, 108, 220 });
        char knum[4]; snprintf(knum, sizeof knum, "%d", (i == 9) ? 0 : (i + 1));
        ui_text_shadow(knum, (int)sl.x + 3, (int)sl.y + 2, 13, i == 9 ? GOLD : WHITE);
        if (ui->cursor_mode && !ui->pause_menu && CheckCollisionPointRec(GetMousePosition(), sl) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            ed_ui_select_slot(ui, i);
    }
    if (ui->hotbar_slot == 9) snprintf(buf, sizeof buf, "第10格[0]: 选区工具 (左键Pos1 · 右键Pos2 · F填充 / H空心墙 / X清空)");
    else snprintf(buf, sizeof buf, "当前: minecraft:%s (%s)  |  [Alt]切换 T/CT/A/B 点", mc_jar_info(ui->sel_mat)->name, ed_shape_name(ui->sel_shape));
    ui_text(buf, (int)(hx + 14), (int)(hy + hh - 16), 13, (Color){ 238, 232, 206, 255 });

    draw_pause_and_help(ui, sw, sh);
    if (ui->toast_t > 0.0f) {
        ui->toast_t -= GetFrameTime();
        float tw = 490.0f, tx = (sw - tw) * 0.5f;
        ui_panel((Rectangle){ tx, 72, tw, 40 });
        int mw = ui_measure(ui->toast_msg, 17);
        ui_text_shadow(ui->toast_msg, (int)(tx + (tw - mw) * 0.5f), 83, 17, (Color){ 126, 240, 152, 255 });
    }
}
