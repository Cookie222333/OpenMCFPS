#include "menu.h"

#include <math.h>
#include <stdio.h>
#include "raylib.h"
#include "audio.h"
#include "avatar.h"
#include "display.h"
#include "font_ui.h"
#include "lang.h"
#include "mc_model.h"
#include "mc_skin.h"
#include "panorama.h"
#include "ui_core.h"
#include "win_ime.h"

static int   skin_field = 1;
static int   pose_mode  = 0; // 0=idle, 1=run, 2=crouch, 3=jump, 4=reload
static float skin_yaw   = 0.35f;

MenuAction ui_draw_skin(UiScreen *scr, ClientConfig *cfg, float t)
{
    int sw = display_w(), sh = display_h();
    panorama_draw(t, 72.0f);
    DrawRectangleGradientH(0, 0, (int)(sw * 0.48f), sh, (Color){ 8, 12, 20, 200 }, (Color){ 8, 12, 20, 40 });

    Vector2 mp = display_mouse();
    if (mp.x > sw * 0.46f && IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        skin_yaw += GetMouseDelta().x * 0.012f;

    Camera3D cam = { { 0.85f, 1.36f, 3.35f }, { -0.58f, 0.96f, 0.0f }, { 0, 1, 0 }, 42.0f, CAMERA_PERSPECTIVE };
    BeginMode3D(cam);
    DrawCylinder((Vector3){ 0, -0.06f, 0 }, 0.82f, 0.88f, 0.06f, 24, (Color){ 54, 114, 174, 215 });
    McAnim ma = {
        pose_mode == 1 ? t * 7.8f : (pose_mode == 2 ? t * 3.5f : t * 1.4f),
        pose_mode == 1 ? 0.98f : (pose_mode == 2 ? 0.48f : 0.12f),
        0.0f, t,
        pose_mode == 4 ? fmodf(t * 0.65f, 1.0f) : 0.0f,
        pose_mode == 1 ? sinf(t * 2.4f) * 0.72f : 0.0f,
        pose_mode == 2 ? 0.55f : 0.0f,
        pose_mode == 2 ? 1 : 0,
        pose_mode == 3 ? 1 : 0,
        cfg->primary_weap, -1, 0, 1, 1, 0, 0.0f
    };
    mc_draw_player(mc_skin_get(cfg->name), (Vector3){ 0, 0, 0 }, skin_yaw, &ma);
    EndMode3D();

    Rectangle left = { ui_s(46.0f), ui_s(44.0f), ui_s(560.0f), (float)sh - ui_s(88.0f) };
    ui_panel_titled(left, "正版 MC 皮肤与自定义头像", (Color){ 246, 192, 68, 255 });

    float fx = left.x + ui_s(28.0f), fw = left.width - ui_s(56.0f);
    // Top row: live avatar preview + MC name input
    Rectangle av_r = { fx, left.y + ui_s(76.0f), ui_s(92.0f), ui_s(92.0f) };
    avatar_draw(cfg->name, 1, cfg->avatar_style, av_r, 0);
    ui_text_field((Rectangle){ fx + ui_s(108.0f), left.y + ui_s(108.0f), fw - ui_s(108.0f), ui_s(50.0f) },
                  L(STR_LBL_NAME), cfg->name, NAME_LEN, 1, &skin_field, 0);

    float hw = (fw - ui_s(12.0f)) * 0.5f;
    if (ui_button((Rectangle){ fx, left.y + ui_s(182.0f), hw, ui_s(48.0f) },
                  L(STR_BTN_FETCH), (Color){ 72, 198, 255, 255 })) {
        audio_play(SFX_CLICK, 0.6f); mc_skin_request(cfg->name);
    }
    if (ui_button((Rectangle){ fx + hw + ui_s(12.0f), left.y + ui_s(182.0f), hw, ui_s(48.0f) },
                  "选择本地图片头像", (Color){ 246, 192, 68, 255 })) {
        char picked[160] = { 0 };
        if (win_pick_image_file(picked, (int)sizeof picked)) {
            if (avatar_load_custom(picked)) snprintf(cfg->avatar_path, sizeof cfg->avatar_path, "%s", picked);
            audio_play(SFX_CLICK, 0.6f);
        }
    }

    static const char *FRMS[4] = { "银钢边框", "翡翠边框", "鎏金边框", "绯红边框" };
    if (ui_button((Rectangle){ fx, left.y + ui_s(242.0f), hw, ui_s(44.0f) },
                  TextFormat("头像框: %s", FRMS[cfg->avatar_style % 4]), (Color){ 162, 146, 255, 255 })) {
        cfg->avatar_style = (cfg->avatar_style + 1) % 4; audio_play(SFX_CLICK, 0.45f);
    }
    if (ui_button((Rectangle){ fx + hw + ui_s(12.0f), left.y + ui_s(242.0f), hw, ui_s(44.0f) },
                  "恢复 MC 皮肤头像", (Color){ 156, 172, 192, 255 })) {
        cfg->avatar_path[0] = '\0'; avatar_clear_custom(); audio_play(SFX_CLICK, 0.45f);
    }

    ui_text_shadow(mc_skin_status(cfg->name), (int)fx, (int)(left.y + ui_s(302.0f)), ui_fs(19), (Color){ 146, 232, 255, 255 });
    ui_text_shadow(avatar_has_custom() ? "当前头像: 已加载本地自定义图片（顶部比分栏同步显示）"
                                       : "当前头像: 自动裁取正版 MC 皮肤脸部与帽子外层",
                   (int)fx, (int)(left.y + ui_s(334.0f)), ui_fs(16), LIGHTGRAY);

    ui_text_shadow("无缝关节动作预览 (拖动右侧角色 360° 旋转)",
                   (int)fx, (int)(left.y + ui_s(380.0f)), ui_fs(19), GOLD);
    static const char *POSES[5] = { "戒备待机", "大幅侧倾跑", "屈膝蹲伏", "腾空跳跃", "换弹动作" };
    float pw = (fw - ui_s(12.0f)) * 0.5f, ph = ui_s(46.0f);
    for (int i = 0; i < 5; i++) {
        Rectangle pr = { fx + (i % 2) * (pw + ui_s(12.0f)),
                         left.y + ui_s(416.0f) + (i / 2) * (ph + ui_s(10.0f)), pw, ph };
        if (ui_tab(pr, POSES[i], pose_mode == i)) { audio_play(SFX_CLICK, 0.45f); pose_mode = i; }
    }

    if (ui_button((Rectangle){ fx, left.y + left.height - ui_s(74.0f), fw, ui_s(54.0f) },
                  L(STR_BTN_SAVE), (Color){ 68, 212, 128, 255 })) {
        audio_play(SFX_CLICK, 0.6f); *scr = SCR_MAIN; return ACT_SAVE_SETTINGS;
    }
    return ACT_NONE;
}
