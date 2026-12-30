#include "menu.h"

#include <math.h>
#include "raylib.h"
#include "audio.h"
#include "display.h"
#include "font_ui.h"
#include "lang.h"
#include "mc_model.h"
#include "mc_skin.h"
#include "panorama.h"
#include "ui_core.h"

static UiScreen ret_from_settings = SCR_MAIN;
static UiScreen ret_from_buy      = SCR_MAIN;
static float    hero_yaw          = -0.35f;

static MenuAction draw_main(UiScreen *scr, ClientConfig *cfg)
{
    int sw = display_w(), sh = display_h();
    float t = (float)GetTime();
    panorama_draw(t, 72.0f);

    // Subtle dark vignette gradient behind left menu column for effortless readability
    DrawRectangleGradientH(0, 0, (int)(sw * 0.52f), sh, (Color){ 8, 12, 20, 195 }, (Color){ 8, 12, 20, 0 });

    // Top OpenMCFPS brand emblem
    ui_brand_logo(sw / 2, (int)ui_s(34.0f), t);

    // Interactive 3D Minecraft character turntable on right half: head smoothly tracks mouse + custom showcase weapon/knife!
    Vector2 mp = display_mouse();
    if (mp.x > sw * 0.52f && IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        hero_yaw += GetMouseDelta().x * 0.012f;
    float head_yaw = 0.0f, head_pit = 0.0f;
    if (mp.x > 1.0f || mp.y > 1.0f) {
        head_yaw = ((mp.x - sw * 0.72f) / (float)(sw > 0 ? sw : 1)) * 56.0f;
        head_pit = ((sh * 0.38f - mp.y) / (float)(sh > 0 ? sh : 1)) * 0.65f;
        if (head_yaw > 28.0f) head_yaw = 28.0f; if (head_yaw < -28.0f) head_yaw = -28.0f;
        if (head_pit > 0.28f) head_pit = 0.28f; if (head_pit < -0.22f) head_pit = -0.22f;
    }

    Camera3D cam = { { -0.92f, 1.38f, 4.35f }, { -0.92f, 0.84f, 0.0f }, { 0, 1, 0 }, 38.0f, CAMERA_PERSPECTIVE };
    BeginMode3D(cam);
    DrawCylinder((Vector3){ 0, -0.06f, 0 }, 0.76f, 0.82f, 0.06f, 24, (Color){ 54, 114, 174, 210 });
    DrawCylinderWires((Vector3){ 0, -0.05f, 0 }, 0.78f, 0.83f, 0.06f, 24, (Color){ 116, 214, 255, 220 });
    McAnim ma = { t * 1.6f, 0.12f, head_pit, t, 0.0f, 0.0f, 0.0f, 0, 0, cfg->menu_weapon, -1, 0, 1, 1, 0, head_yaw };
    mc_draw_player(mc_skin_get(cfg->name), (Vector3){ 0, 0, 0 }, hero_yaw + sinf(t * 0.45f) * 0.12f, &ma);
    EndMode3D();

    // Custom showcase weapon/knife/C4 switcher tucked neatly below right turntable!
    float sw_y = sh - ui_s(96.0f), sw_x = sw * 0.59f;
    if (ui_button((Rectangle){ sw_x, sw_y, ui_s(54.0f), ui_s(42.0f) }, "<", (Color){ 72, 198, 255, 255 })) {
        cfg->menu_weapon = (cfg->menu_weapon + WEAP_COUNT - 1) % WEAP_COUNT; audio_play(SFX_CLICK, 0.45f);
    }
    Rectangle wlbl = { sw_x + ui_s(62.0f), sw_y, ui_s(296.0f), ui_s(42.0f) };
    ui_panel(wlbl);
    const char *wn = lang_weapon_name(cfg->menu_weapon);
    ui_text_shadow(wn, (int)(wlbl.x + (wlbl.width - ui_measure(wn, ui_fs(19))) * 0.5f), (int)(wlbl.y + ui_s(11.0f)), ui_fs(19), GOLD);
    if (ui_button((Rectangle){ sw_x + ui_s(366.0f), sw_y, ui_s(54.0f), ui_s(42.0f) }, ">", (Color){ 72, 198, 255, 255 })) {
        cfg->menu_weapon = (cfg->menu_weapon + 1) % WEAP_COUNT; audio_play(SFX_CLICK, 0.45f);
    }

    // Clean large responsive navigation buttons on left column (spaced clearly below big title!)
    float bx = sw * 0.075f;
    float bw = ui_s(470.0f), bh = ui_s(62.0f), gap = ui_s(14.0f);
    float y0 = ui_s(292.0f);
    Color c_green = (Color){ 68, 212, 128, 255 };
    Color c_cyan  = (Color){ 72, 198, 255, 255 };
    Color c_gold  = (Color){ 246, 192, 68, 255 };
    Color c_red   = (Color){ 236, 82, 74, 255 };

    if (ui_button((Rectangle){ bx, y0 + 0 * (bh + gap), bw, bh }, L(STR_BTN_HOST), c_green)) {
        audio_play(SFX_CLICK, 0.6f); *scr = SCR_HOST;
    }
    if (ui_button((Rectangle){ bx, y0 + 1 * (bh + gap), bw, bh }, L(STR_BTN_JOIN), c_cyan)) {
        audio_play(SFX_CLICK, 0.6f); *scr = SCR_JOIN;
    }
    if (ui_button((Rectangle){ bx, y0 + 2 * (bh + gap), bw, bh }, L(STR_BTN_SOLO), c_cyan)) {
        audio_play(SFX_CLICK, 0.6f); return ACT_SOLO;
    }
    if (ui_button((Rectangle){ bx, y0 + 3 * (bh + gap), bw, bh }, L(STR_BTN_ARMORY), c_gold)) {
        audio_play(SFX_CLICK, 0.6f); ret_from_buy = SCR_MAIN; *scr = SCR_BUY;
    }
    if (ui_button((Rectangle){ bx, y0 + 4 * (bh + gap), bw, bh }, L(STR_BTN_SKIN), c_gold)) {
        audio_play(SFX_CLICK, 0.6f); *scr = SCR_SKIN;
    }
    float hw = (bw - gap) * 0.5f;
    if (ui_button((Rectangle){ bx, y0 + 5 * (bh + gap), hw, bh }, L(STR_BTN_SETTINGS), c_cyan)) {
        audio_play(SFX_CLICK, 0.6f); ret_from_settings = SCR_MAIN; *scr = SCR_SETTINGS;
    }
    if (ui_button((Rectangle){ bx + hw + gap, y0 + 5 * (bh + gap), hw, bh }, L(STR_BTN_QUIT), c_red)) {
        audio_play(SFX_CLICK, 0.6f); return ACT_QUIT;
    }

    // Crisp right-side hint & bottom status bar
    const char *hint = "鼠标按住右侧角色可 360° 拖拽预览 · [F11] 无边框全屏";
    int hfs = ui_fs(17);
    ui_text_shadow(hint, sw - ui_measure(hint, hfs) - (int)ui_s(28.0f), sh - (int)ui_s(62.0f), hfs, (Color){ 186, 214, 240, 215 });

    int ffs = ui_fs(17);
    ui_text_shadow(TextFormat("OpenMCFPS v6.0 CozyUI+  |  %dx%d  %s", sw, sh,
                              display_is_fullscreen() ? "无边框全屏" : "窗口模式"),
                   (int)ui_s(24.0f), sh - (int)ui_s(34.0f), ffs, (Color){ 210, 224, 240, 220 });
    const char *id_str = TextFormat("MC ID: %s  |  主武器: %s", cfg->name, lang_weapon_name(cfg->primary_weap));
    ui_text_shadow(id_str, sw - ui_measure(id_str, ffs) - (int)ui_s(24.0f), sh - (int)ui_s(34.0f), ffs, (Color){ 142, 232, 255, 240 });
    return ACT_NONE;
}

static MenuAction draw_pause(UiScreen *scr, const ClientWorld *w)
{
    int sw = display_w(), sh = display_h();
    DrawRectangle(0, 0, sw, sh, (Color){ 8, 12, 20, 185 });
    float pw = ui_s(480.0f), ph = ui_s(530.0f);
    Rectangle box = { (sw - pw) * 0.5f, (sh - ph) * 0.5f, pw, ph };
    ui_panel_titled(box, L(STR_TITLE_PAUSED), (Color){ 72, 198, 255, 255 });

    float bx = box.x + ui_s(36.0f), bw = pw - ui_s(72.0f), bh = ui_s(54.0f), gap = ui_s(12.0f);
    float y0 = box.y + ui_s(74.0f);
    if (ui_button((Rectangle){ bx, y0 + 0 * (bh + gap), bw, bh }, L(STR_BTN_RESUME), (Color){ 68, 212, 128, 255 }))
        return ACT_RESUME;
    if (ui_button((Rectangle){ bx, y0 + 1 * (bh + gap), bw, bh },
                  (w && w->spec_manual) ? "退出自由观战 [M]" : "切换观战视角 [M]", (Color){ 162, 146, 255, 255 }))
        return ACT_TOGGLE_SPEC;
    if (ui_button((Rectangle){ bx, y0 + 2 * (bh + gap), bw, bh }, L(STR_TITLE_LOADOUT), (Color){ 246, 192, 68, 255 })) {
        ret_from_buy = SCR_PLAYING; *scr = SCR_BUY;
    }
    if (ui_button((Rectangle){ bx, y0 + 3 * (bh + gap), bw, bh }, L(STR_BTN_SETTINGS), (Color){ 72, 198, 255, 255 })) {
        ret_from_settings = SCR_PAUSED; *scr = SCR_SETTINGS;
    }
    int row = 4;
    if (w && w->online) {
        if (ui_button((Rectangle){ bx, y0 + row * (bh + gap), bw, bh }, L(STR_BTN_RECONNECT), (Color){ 72, 198, 255, 255 }))
            return ACT_RECONNECT;
        row++;
    }
    if (ui_button((Rectangle){ bx, y0 + row * (bh + gap), bw, bh }, L(STR_BTN_MENU), (Color){ 236, 82, 74, 255 }))
        return ACT_DISCONNECT;
    return ACT_NONE;
}

MenuAction menu_update_draw(UiScreen *scr, ClientConfig *cfg, const ClientWorld *w, const char *net_msg)
{
    // Fix buy-menu Back bug: ALWAYS return to SCR_PLAYING whenever inside an active match or Practice range!
    int in_world = (w && (w->online || w->players[0].active));
    UiScreen buy_ret = in_world ? SCR_PLAYING : SCR_MAIN;
    UiScreen set_ret = in_world ? SCR_PAUSED  : SCR_MAIN;
    switch (*scr) {
    case SCR_MAIN:     return draw_main(scr, cfg);
    case SCR_JOIN:     return ui_draw_join(scr, cfg, net_msg);
    case SCR_HOST:     return ui_draw_host(scr, cfg);
    case SCR_BUY:      return ui_draw_buy(scr, cfg, w, buy_ret);
    case SCR_SKIN:     return ui_draw_skin(scr, cfg, (float)GetTime());
    case SCR_SETTINGS: return ui_draw_settings(scr, cfg, set_ret);
    case SCR_PAUSED:   return draw_pause(scr, w);
    default:           return ACT_NONE;
    }
}
