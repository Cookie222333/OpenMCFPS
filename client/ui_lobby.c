#include "menu.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "raylib.h"
#include "audio.h"
#include "custom_map.h"
#include "display.h"
#include "font_ui.h"
#include "lang.h"
#include "map.h"
#include "panorama.h"
#include "ui_core.h"
#include "win_ime.h"

static int  lobby_field = 1, port_synced = 0;
static char port_buf[12] = "27015";
static Map  preview_map;
static int  preview_idx = -1;

static void sync_port(ClientConfig *cfg, int to_cfg)
{
    if (to_cfg) { int p = atoi(port_buf); if (p > 0 && p <= 65535) cfg->port = p; }
    else if (!port_synced) { snprintf(port_buf, sizeof port_buf, "%d", cfg->port); port_synced = 1; }
}

static void draw_map_preview(int map_idx, Rectangle r)
{
    if (preview_idx != map_idx) { map_load(&preview_map, map_idx); preview_idx = map_idx; }
    ui_panel_titled(r, TextFormat("战术平面预览 · %s", lang_map_name(map_idx)), (Color){ 246, 192, 68, 255 });

    float pad = ui_s(22.0f);
    float top = r.y + ui_s(62.0f);
    float aw = r.width - pad * 2.0f, ah = r.height - ui_s(110.0f);
    float sz = aw < ah ? aw : ah;
    float cell = sz / (float)(preview_map.w > preview_map.h ? preview_map.w : preview_map.h);
    float ox = r.x + (r.width - preview_map.w * cell) * 0.5f;
    float oy = top + (ah - preview_map.h * cell) * 0.5f;

    DrawRectangle((int)ox - 4, (int)oy - 4, (int)(preview_map.w * cell) + 8, (int)(preview_map.h * cell) + 8, (Color){ 8, 12, 18, 235 });
    for (int gz = 0; gz < preview_map.h; gz++) {
        for (int gx = 0; gx < preview_map.w; gx++) {
            MapCell c = preview_map.cells[gz][gx];
            if (c.low_dm >= 40) continue;
            Color col = (c.ceil_top_dm > c.ceil_bot_dm && c.ceil_top_dm <= 35) ? (Color){ 110, 174, 224, 235 }
                      : (c.low_dm >= 10 ? (Color){ 186, 158, 114, 220 } : (Color){ 72, 86, 106, 220 });
            DrawRectangle((int)(ox + gx * cell), (int)(oy + gz * cell),
                          (int)ceilf(cell), (int)ceilf(cell), col);
        }
    }
    float inv = cell / MAP_CS(&preview_map);
    for (int si = 0; si < 2; si++) {
        if (!preview_map.sites[si].valid) continue;
        int sx = (int)(ox + preview_map.sites[si].x * inv);
        int sy = (int)(oy + preview_map.sites[si].z * inv);
        Color sc = si == 0 ? (Color){ 255, 92, 82, 255 } : (Color){ 255, 206, 62, 255 };
        DrawCircleLines(sx, sy, preview_map.sites[si].radius * inv, sc);
        ui_text_shadow(si == 0 ? "A" : "B", sx - 6, sy - 10, ui_fs(20), sc);
    }
    const char *cap = (map_idx == 0) ? "60×60 1.5x 精雕: T高台 / A大+A坑 / 小道 / 中门 / B洞"
                    : (map_idx == 1 ? "Aim_Botz 360° 中心高台练枪场（[K]移动靶 [L]护甲 [J]距离）"
                                    : "自定义导入地图 · 可直接将 .omcv / .txt 文件拖入游戏窗口导入");
    int cfs = ui_fs(17);
    ui_text_shadow(cap, (int)(r.x + (r.width - ui_measure(cap, cfs)) * 0.5f), (int)(r.y + r.height - ui_s(34.0f)), cfs, (Color){ 188, 214, 240, 235 });
}

MenuAction ui_draw_host(UiScreen *scr, ClientConfig *cfg)
{
    int sw = display_w(), sh = display_h();
    sync_port(cfg, 0);
    panorama_draw((float)GetTime(), 72.0f);
    DrawRectangle(0, 0, sw, sh, (Color){ 8, 12, 20, 145 });

    float pw = ui_s(1240.0f), ph = ui_s(660.0f);
    float px = (sw - pw) * 0.5f, py = (sh - ph) * 0.5f;
    Rectangle left = { px, py, ui_s(580.0f), ph };
    Rectangle right = { px + ui_s(604.0f), py, pw - ui_s(604.0f), ph };

    ui_panel_titled(left, L(STR_TITLE_HOST), (Color){ 68, 212, 128, 255 });
    draw_map_preview(cfg->host_map, right);

    float fx = left.x + ui_s(34.0f), fw = left.width - ui_s(68.0f), bh = ui_s(52.0f);
    ui_text_field((Rectangle){ fx, left.y + ui_s(96.0f), fw, bh }, L(STR_LBL_NAME), cfg->name, NAME_LEN, 1, &lobby_field, 0);
    ui_text_field((Rectangle){ fx, left.y + ui_s(192.0f), ui_s(220.0f), bh }, L(STR_LBL_PORT), port_buf, 8, 3, &lobby_field, 1);

    float mw_btn = fw - ui_s(154.0f);
    if (ui_button((Rectangle){ fx, left.y + ui_s(272.0f), mw_btn, bh },
                  TextFormat("%s:  %s", L(STR_LBL_MAP), lang_map_name(cfg->host_map)), (Color){ 246, 192, 68, 255 })) {
        audio_play(SFX_CLICK, 0.5f);
        cfg->host_map = (cfg->host_map + 1) % map_count();
    }
    if (ui_button((Rectangle){ fx + mw_btn + ui_s(10.0f), left.y + ui_s(272.0f), ui_s(144.0f), bh },
                  "导入地图", (Color){ 88, 212, 168, 255 })) {
        char mp[512] = { 0 }, code[32] = { 0 };
        if (win_pick_map_file(mp, (int)sizeof mp)) {
            int idx = custom_map_import_file(mp, code, (int)sizeof code);
            if (idx >= 0) {
                cfg->host_map = idx; preview_idx = -1;
                custom_map_notify(TextFormat("已导入自定义地图 [%s]，点击开始即可游玩!", code));
            } else custom_map_notify("导入失败: 请选择有效的 .omcv / .txt 地图文件");
        }
    }
    StrId mids[3] = { STR_MODE_DEFUSE, STR_MODE_FFA, STR_MODE_TDM };
    if (ui_button((Rectangle){ fx, left.y + ui_s(340.0f), fw, bh },
                  TextFormat("%s:  %s", L(STR_LBL_MODE), L(mids[cfg->host_mode % 3])), (Color){ 72, 198, 255, 255 })) {
        audio_play(SFX_CLICK, 0.5f);
        cfg->host_mode = (cfg->host_mode + 1) % 3;
    }
    if (ui_button((Rectangle){ fx, left.y + ui_s(408.0f), fw, bh },
                  TextFormat("%s:  %d 名 AI 战术机器人", L(STR_LBL_BOTS), cfg->host_bots), (Color){ 72, 198, 255, 255 })) {
        audio_play(SFX_CLICK, 0.5f);
        cfg->host_bots = (cfg->host_bots + 1) % 10;
    }
    static const char *SKY_NAMES[6] = { "晴朗日照 (光追)", "动态昼夜循环", "金色黄昏 (长影)", "阴雨湿滑 (3D雨+倒影)", "雷暴闪电 (暴雨+闪雷)", "极光雪夜 (3D飘雪)" };
    if (ui_button((Rectangle){ fx, left.y + ui_s(476.0f), fw, bh },
                  TextFormat("天气与光影[P]:  %s", SKY_NAMES[cfg->sky_style % 6]), (Color){ 162, 146, 255, 255 })) {
        audio_play(SFX_CLICK, 0.5f);
        cfg->sky_style = (cfg->sky_style + 1) % 6;
    }

    ui_text_shadow("提示: 支持直接拖拽 .omcv / .txt 地图文件到游戏窗口导入 · [P]切天气 [M]观战",
                   (int)fx, (int)(left.y + ui_s(538.0f)), ui_fs(15), (Color){ 162, 224, 198, 235 });

    float hw = (fw - ui_s(16.0f)) * 0.5f;
    if (ui_button((Rectangle){ fx, left.y + ph - ui_s(84.0f), hw, ui_s(56.0f) }, L(STR_BTN_START), (Color){ 68, 212, 128, 255 })) {
        audio_play(SFX_CLICK, 0.6f); sync_port(cfg, 1); return ACT_HOST;
    }
    if (ui_button((Rectangle){ fx + hw + ui_s(16.0f), left.y + ph - ui_s(84.0f), hw, ui_s(56.0f) }, L(STR_BTN_BACK), (Color){ 152, 168, 190, 255 })) {
        audio_play(SFX_CLICK, 0.5f); *scr = SCR_MAIN;
    }
    return ACT_NONE;
}

MenuAction ui_draw_join(UiScreen *scr, ClientConfig *cfg, const char *net_msg)
{
    int sw = display_w(), sh = display_h();
    sync_port(cfg, 0);
    panorama_draw((float)GetTime(), 72.0f);
    DrawRectangle(0, 0, sw, sh, (Color){ 8, 12, 20, 145 });

    float pw = ui_s(620.0f), ph = ui_s(520.0f);
    Rectangle box = { (sw - pw) * 0.5f, (sh - ph) * 0.5f, pw, ph };
    ui_panel_titled(box, L(STR_TITLE_JOIN), (Color){ 72, 198, 255, 255 });

    float fx = box.x + ui_s(42.0f), fw = pw - ui_s(84.0f), bh = ui_s(52.0f);
    ui_text_field((Rectangle){ fx, box.y + ui_s(104.0f), fw, bh }, L(STR_LBL_NAME), cfg->name, NAME_LEN, 1, &lobby_field, 0);
    ui_text_field((Rectangle){ fx, box.y + ui_s(204.0f), fw, bh }, L(STR_LBL_HOST), cfg->last_host, 64, 2, &lobby_field, 0);
    ui_text_field((Rectangle){ fx, box.y + ui_s(304.0f), ui_s(220.0f), bh }, L(STR_LBL_PORT), port_buf, 8, 3, &lobby_field, 1);

    if (net_msg && net_msg[0])
        ui_text_shadow(net_msg, (int)(fx + ui_s(244.0f)), (int)(box.y + ui_s(318.0f)), ui_fs(19), GOLD);

    float hw = (fw - ui_s(16.0f)) * 0.5f;
    if (ui_button((Rectangle){ fx, box.y + ph - ui_s(88.0f), hw, ui_s(58.0f) }, L(STR_BTN_CONNECT), (Color){ 68, 212, 128, 255 })) {
        audio_play(SFX_CLICK, 0.6f); sync_port(cfg, 1); return ACT_JOIN;
    }
    if (ui_button((Rectangle){ fx + hw + ui_s(16.0f), box.y + ph - ui_s(88.0f), hw, ui_s(58.0f) }, L(STR_BTN_BACK), (Color){ 152, 168, 190, 255 })) {
        audio_play(SFX_CLICK, 0.5f); *scr = SCR_MAIN;
    }
    return ACT_NONE;
}
