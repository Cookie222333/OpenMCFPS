#include "menu.h"

#include <math.h>
#include "raylib.h"
#include "audio.h"
#include "display.h"
#include "font_ui.h"
#include "gun_models.h"
#include "hud.h"
#include "hud_optics.h"
#include "lang.h"
#include "panorama.h"
#include "textures.h"
#include "ui_core.h"

static int cur_tab = 0; // 0=Display, 1=Controls, 2=Crosshair, 3=Audio & Optics
static int pv_bg   = 0; // crosshair preview background cycle

static void draw_tab_display(Rectangle area, ClientConfig *cfg)
{
    float x = area.x + ui_s(36.0f), y = area.y + ui_s(22.0f), w = ui_s(660.0f), h = ui_s(50.0f), gap = ui_s(14.0f);
    if (ui_button((Rectangle){ x, y + 0 * (h + gap), w, h },
                  TextFormat("%s:  %s", L(STR_SET_FULL), L(cfg->fullscreen ? STR_ON : STR_OFF)),
                  (Color){ 72, 198, 255, 255 })) {
        cfg->fullscreen = !cfg->fullscreen;
        display_set_fullscreen(cfg->fullscreen);
        audio_play(SFX_CLICK, 0.55f);
    }
    static const char *QNAM[5] = {
        "低 (无阴影·极限帧率)", "中 (2048px 硬件实时阴影)", "高 (柔和PCF阴影+湿面高光)",
        "极高 (1024枪模+柔和光影+GI)", "至臻 (全套MC柔和电影光影)"
    };
    if (ui_button((Rectangle){ x, y + 1 * (h + gap), w, h },
                  TextFormat("%s:  %s", L(STR_SET_QUAL), QNAM[cfg->quality % 5]),
                  cfg->quality >= 4 ? (Color){ 255, 168, 64, 255 } : (cfg->quality == 3 ? GOLD : (Color){ 68, 212, 128, 255 }))) {
        cfg->quality = (cfg->quality + 1) % 5;
        textures_set_quality(cfg->quality);
        gun_models_set_quality(cfg->quality);
        audio_play(SFX_UI_SWITCH, 0.55f);
    }
    static const char *WNAM[6] = { "晴朗日照", "动态昼夜循环", "金色黄昏长影", "阴雨湿滑(3D雨+倒影)", "雷暴闪电", "极光雪夜(3D飘雪)" };
    if (ui_button((Rectangle){ x + w + ui_s(14.0f), y + 1 * (h + gap), ui_s(360.0f), h },
                  TextFormat("天气[P]: %s", WNAM[cfg->sky_style % 6]), (Color){ 152, 140, 255, 255 })) {
        cfg->sky_style = (cfg->sky_style + 1) % 6;
        audio_play(SFX_UI_SWITCH, 0.55f);
    }
    ui_slider((Rectangle){ x, y + 2 * (h + gap), w, h }, L(STR_SET_FOV), &cfg->fov, 65.0f, 105.0f, "%s: %.0f°");

    // Shadow intensity & shadow scale/size sliders (right column, live real-time tuning!)
    float rx2 = x + w + ui_s(14.0f), rw2 = ui_s(360.0f);
    float sh_pct = cfg->shadow_strength * 100.0f;
    if (ui_slider((Rectangle){ rx2, y + 0 * (h + gap), rw2, h }, "光影强度", &sh_pct, 0.0f, 150.0f, "%s: %.0f%%"))
        cfg->shadow_strength = sh_pct * 0.01f;
    float sz_pct = cfg->shadow_size * 100.0f;
    if (ui_slider((Rectangle){ rx2, y + 2 * (h + gap), rw2, h }, "光影大小/范围", &sz_pct, 50.0f, 200.0f, "%s: %.0f%%"))
        cfg->shadow_size = sz_pct * 0.01f;

    // 3 Independent HUD Telemetry Switches (FPS / Ping / Server Tick)
    float sw3 = (w - ui_s(20.0f)) / 3.0f, ty = y + 3 * (h + gap);
    if (ui_button((Rectangle){ x, ty, sw3, h }, TextFormat("FPS: %s", cfg->show_fps ? "开" : "关"),
                  cfg->show_fps ? (Color){ 68, 212, 128, 255 } : GRAY)) { cfg->show_fps = !cfg->show_fps; audio_play(SFX_UI_SWITCH, 0.45f); }
    if (ui_button((Rectangle){ x + sw3 + ui_s(10.0f), ty, sw3, h }, TextFormat("延迟: %s", cfg->show_ping ? "开" : "关"),
                  cfg->show_ping ? (Color){ 72, 198, 255, 255 } : GRAY)) { cfg->show_ping = !cfg->show_ping; audio_play(SFX_UI_SWITCH, 0.45f); }
    if (ui_button((Rectangle){ x + (sw3 + ui_s(10.0f)) * 2.0f, ty, sw3, h }, TextFormat("Tick: %s", cfg->show_tick ? "开" : "关"),
                  cfg->show_tick ? (Color){ 246, 192, 68, 255 } : GRAY)) { cfg->show_tick = !cfg->show_tick; audio_play(SFX_UI_SWITCH, 0.45f); }

    Rectangle note = { x, ty + h + ui_s(20.0f), area.width - ui_s(72.0f), ui_s(126.0f) };
    ui_panel(note);
    int fs = ui_fs(18);
    ui_text_shadow(TextFormat("当前渲染: %d×%d (无锁帧)  |  场景纹理: %d×%d  |  2048px 硬件软阴影",
                              display_w(), display_h(), textures_resolution(), textures_resolution()),
                   (int)(note.x + ui_s(20.0f)), (int)(note.y + ui_s(16.0f)), fs, (Color){ 136, 234, 186, 255 });
    ui_text_shadow("· 真MC光影: 2048px 硬件3×3 PCF柔化阴影(零格子伪影) / 雨天水洼反光 / 3D雨雪与闪电",
                   (int)(note.x + ui_s(20.0f)), (int)(note.y + ui_s(48.0f)), fs, WHITE);
    ui_text_shadow("· 局内按 [P] 随时切换 6 种实时天气与动态昼夜循环  |  原生 CozyUI+ 界面",
                   (int)(note.x + ui_s(20.0f)), (int)(note.y + ui_s(82.0f)), fs, LIGHTGRAY);
}

static void draw_tab_controls(Rectangle area, ClientConfig *cfg)
{
    float x = area.x + ui_s(36.0f), y = area.y + ui_s(22.0f), w = ui_s(660.0f), h = ui_s(50.0f), gap = ui_s(14.0f);
    float sens10 = cfg->sensitivity * 1000.0f;
    if (ui_slider((Rectangle){ x, y + 0 * (h + gap), w, h }, L(STR_SET_SENS), &sens10, 0.4f, 10.0f, "%s: %.2f"))
        cfg->sensitivity = sens10 * 0.001f;
    ui_slider((Rectangle){ x, y + 1 * (h + gap), w, h }, L(STR_SET_ADS_SENS), &cfg->ads_sens_mult, 0.25f, 1.0f, "%s: %.2fx");
    ui_slider((Rectangle){ x, y + 2 * (h + gap), w, h }, "横移倾斜角度", &cfg->strafe_tilt_deg, 0.0f, 5.0f, "%s: %.1f°");

    if (ui_button((Rectangle){ x, y + 3 * (h + gap), w, h },
                  TextFormat("%s:  %dms / %d%%", L(STR_SET_NETSIM), cfg->sim_lag_ms, cfg->sim_loss_pct),
                  (Color){ 246, 192, 68, 255 })) {
        if (cfg->sim_lag_ms == 0) { cfg->sim_lag_ms = 150; cfg->sim_loss_pct = 5; }
        else { cfg->sim_lag_ms = 0; cfg->sim_loss_pct = 0; }
        audio_play(SFX_CLICK, 0.55f);
    }

    Rectangle kb = { x, y + 4 * (h + gap) + ui_s(12.0f), area.width - ui_s(72.0f), ui_s(154.0f) };
    ui_panel(kb);
    int fs = ui_fs(18);
    ui_text_shadow("操作键位一览:", (int)(kb.x + ui_s(20.0f)), (int)(kb.y + ui_s(14.0f)), ui_fs(20), GOLD);
    ui_text_shadow("WASD 移动 / 反向急停  |  Shift 静步  |  Ctrl/C 蹲伏  |  Space 跳跃  |  F11 无边框全屏",
                   (int)(kb.x + ui_s(20.0f)), (int)(kb.y + ui_s(48.0f)), fs, WHITE);
    ui_text_shadow("左键 开火  |  右键 开镜(无框红点 / 4x-8x狙镜 / 重刀)  |  R 换弹  |  F 抛刀检视",
                   (int)(kb.x + ui_s(20.0f)), (int)(kb.y + ui_s(80.0f)), fs, WHITE);
    ui_text_shadow("1-4 主/副/刀/C4  |  5 手雷 / 6 闪光 / 7 烟雾 / 8 燃烧瓶  |  Q 瞬切  |  G 丢包  |  B 商店  |  E 安包拆包",
                   (int)(kb.x + ui_s(20.0f)), (int)(kb.y + ui_s(112.0f)), fs, (Color){ 152, 224, 255, 255 });
}

static void draw_tab_crosshair(Rectangle area, ClientConfig *cfg)
{
    CrosshairCfg *xh = &cfg->xh;
    float x = area.x + ui_s(28.0f), y = area.y + ui_s(18.0f);
    float lw = area.width * 0.44f, rx = x + lw + ui_s(26.0f), rw = area.width - lw - ui_s(82.0f);

    // Multi-background live crosshair preview box (Sand / Sky / Dark Tunnel)
    static const Color BGS[3] = { {198,176,136,255}, {122,172,222,255}, {44,50,60,255} };
    Rectangle pv = { x, y, lw, ui_s(235.0f) };
    DrawRectangleRounded(pv, 0.05f, 6, BGS[pv_bg % 3]);
    DrawRectangleRoundedLinesEx(pv, 0.05f, 6, 2.0f, WHITE);
    int anim_gap = (int)(fabsf(sinf((float)GetTime() * 2.2f)) * ui_s(14.0f));
    hud_draw_crosshair((int)(pv.x + pv.width * 0.5f), (int)(pv.y + pv.height * 0.5f), xh, anim_gap);
    ui_text_shadow("实时预览 (动态模拟急停/跑动)", (int)(pv.x + ui_s(14.0f)), (int)(pv.y + ui_s(10.0f)), ui_fs(16), WHITE);
    if (ui_button((Rectangle){ x, pv.y + pv.height + ui_s(12.0f), lw, ui_s(44.0f) },
                  "切换预览背景 (沙漠 / 天空 / 暗道)", (Color){ 72, 198, 255, 255 }))
        pv_bg = (pv_bg + 1) % 3;

    // Color presets below preview
    static const Color PRES[6] = {
        {0,255,200,255}, {40,255,60,255}, {255,255,40,255}, {255,255,255,255}, {255,90,210,255}, {255,60,60,255}
    };
    float pw = (lw - ui_s(50.0f)) / 6.0f;
    for (int i = 0; i < 6; i++) {
        Rectangle pr = { x + i * (pw + ui_s(10.0f)), pv.y + pv.height + ui_s(70.0f), pw, ui_s(42.0f) };
        DrawRectangleRounded(pr, 0.16f, 4, PRES[i]);
        DrawRectangleRoundedLinesEx(pr, 0.16f, 4, 2.0f, BLACK);
        if (CheckCollisionPointRec(display_mouse(), pr) && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            xh_preset(xh, i); audio_play(SFX_CLICK, 0.4f);
        }
    }

    // Right column: clean parameter sliders
    float hw = (rw - ui_s(14.0f)) * 0.5f, bh = ui_s(46.0f), gap = ui_s(12.0f);
    static const char *STYLES[4] = { "静态", "动态(急停)", "仅中心点", "十字+中心点" };
    if (ui_button((Rectangle){ rx, y, hw, bh }, TextFormat("样式: %s", STYLES[xh->style % 4]), (Color){ 72, 198, 255, 255 }))
        xh->style = (xh->style + 1) % 4;
    if (ui_button((Rectangle){ rx + hw + ui_s(14.0f), y, hw, bh },
                  TextFormat("中心点:%s  T型:%s", xh->dot ? "开" : "关", xh->tshape ? "开" : "关"), (Color){ 72, 198, 255, 255 })) {
        if (!xh->dot && !xh->tshape) xh->dot = 1;
        else if (xh->dot && !xh->tshape) xh->tshape = 1;
        else if (xh->dot && xh->tshape) xh->dot = 0;
        else xh->tshape = 0;
    }

    float flen = (float)xh->len, fthk = (float)xh->thick, fgap = (float)xh->gap, fout = (float)xh->outline;
    if (ui_slider((Rectangle){ rx, y + 1 * (bh + gap), hw, bh }, "线条长度", &flen, 0, 20, "%s: %.0f")) xh->len = (int)flen;
    if (ui_slider((Rectangle){ rx + hw + ui_s(14.0f), y + 1 * (bh + gap), hw, bh }, "线条粗细", &fthk, 1, 6, "%s: %.0f")) xh->thick = (int)fthk;
    if (ui_slider((Rectangle){ rx, y + 2 * (bh + gap), hw, bh }, "中心间距", &fgap, 0, 16, "%s: %.0f")) xh->gap = (int)fgap;
    if (ui_slider((Rectangle){ rx + hw + ui_s(14.0f), y + 2 * (bh + gap), hw, bh }, "黑色描边", &fout, 0, 3, "%s: %.0f")) xh->outline = (int)fout;

    float fr = (float)xh->r, fg = (float)xh->g, fb = (float)xh->b;
    float tw3 = (rw - ui_s(20.0f)) / 3.0f;
    if (ui_slider((Rectangle){ rx, y + 3 * (bh + gap), tw3, bh }, "红 R", &fr, 0, 255, "%s: %.0f")) xh->r = (int)fr;
    if (ui_slider((Rectangle){ rx + tw3 + ui_s(10.0f), y + 3 * (bh + gap), tw3, bh }, "绿 G", &fg, 0, 255, "%s: %.0f")) xh->g = (int)fg;
    if (ui_slider((Rectangle){ rx + (tw3 + ui_s(10.0f)) * 2.0f, y + 3 * (bh + gap), tw3, bh }, "蓝 B", &fb, 0, 255, "%s: %.0f")) xh->b = (int)fb;
}

static void draw_tab_audio_optics(Rectangle area, ClientConfig *cfg)
{
    float x = area.x + ui_s(36.0f), y = area.y + ui_s(26.0f), w = ui_s(620.0f), h = ui_s(54.0f), gap = ui_s(18.0f);
    float vol100 = cfg->volume * 100.0f;
    if (ui_slider((Rectangle){ x, y + 0 * (h + gap), w, h }, L(STR_SET_VOL), &vol100, 0.0f, 100.0f, "%s: %.0f%%")) {
        cfg->volume = vol100 * 0.01f;
        audio_set_volume(cfg->volume);
    }
    static const char *OCOLS[4] = { "战术赤红", "荧光翠绿", "冰晶青蓝", "琥珀鎏金" };
    if (ui_button((Rectangle){ x, y + 1 * (h + gap), w, h },
                  TextFormat("%s:  %s", L(STR_SET_OPTIC_COL), OCOLS[cfg->optic_color % 4]),
                  (Color){ 246, 192, 68, 255 })) {
        cfg->optic_color = (cfg->optic_color + 1) % 4;
        audio_play(SFX_CLICK, 0.55f);
    }
    if (ui_button((Rectangle){ x, y + 2 * (h + gap), w, h }, L(STR_SET_LANG), (Color){ 72, 198, 255, 255 })) {
        cfg->lang = cfg->lang == 0 ? 1 : 0;
        lang_set((LangId)cfg->lang);
        audio_play(SFX_CLICK, 0.55f);
    }
}

MenuAction ui_draw_settings(UiScreen *scr, ClientConfig *cfg, UiScreen ret_scr)
{
    int sw = display_w(), sh = display_h();
    if (ret_scr == SCR_MAIN) panorama_draw((float)GetTime(), 72.0f);
    else DrawRectangle(0, 0, sw, sh, (Color){ 8, 12, 20, 205 });

    float pw = ui_s(1400.0f), ph = ui_s(780.0f);
    if (pw > sw - ui_s(48.0f)) pw = sw - ui_s(48.0f);
    if (ph > sh - ui_s(48.0f)) ph = sh - ui_s(48.0f);
    Rectangle box = { (sw - pw) * 0.5f, (sh - ph) * 0.5f, pw, ph };
    ui_panel_titled(box, L(STR_TITLE_SETTINGS), (Color){ 72, 198, 255, 255 });

    // Clean 4-tab top bar
    static const char *TABS[4] = { "画面与显示", "控制与按键", "准心自定义", "音效与瞄具" };
    float tx0 = box.x + ui_s(28.0f), tw = (pw - ui_s(56.0f) - ui_s(36.0f)) / 4.0f;
    for (int i = 0; i < 4; i++) {
        Rectangle tr = { tx0 + i * (tw + ui_s(12.0f)), box.y + ui_s(66.0f), tw, ui_s(46.0f) };
        if (ui_tab(tr, TABS[i], cur_tab == i)) { audio_play(SFX_CLICK, 0.45f); cur_tab = i; }
    }

    Rectangle content = { box.x + ui_s(12.0f), box.y + ui_s(122.0f), pw - ui_s(24.0f), ph - ui_s(216.0f) };
    if (cur_tab == 0) draw_tab_display(content, cfg);
    else if (cur_tab == 1) draw_tab_controls(content, cfg);
    else if (cur_tab == 2) draw_tab_crosshair(content, cfg);
    else draw_tab_audio_optics(content, cfg);

    if (ui_button((Rectangle){ (sw - ui_s(340.0f)) * 0.5f, box.y + ph - ui_s(76.0f), ui_s(340.0f), ui_s(54.0f) },
                  L(STR_BTN_SAVE), (Color){ 68, 212, 128, 255 })) {
        audio_play(SFX_CLICK, 0.6f); *scr = ret_scr; return ACT_SAVE_SETTINGS;
    }
    return ACT_NONE;
}
