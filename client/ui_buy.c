#include "menu.h"

#include <math.h>
#include <stdio.h>
#include "raylib.h"
#include "rlgl.h"
#include "audio.h"
#include "display.h"
#include "font_ui.h"
#include "gun_models.h"
#include "lang.h"
#include "panorama.h"
#include "ui_core.h"
#include "weapons.h"

static int buy_tab = 3; // 0=Pistols, 1=SMGs, 2=Heavy, 3=Rifles/Snipers, 4=Armor/Nades
static int preview_weap = WEAP_AK47;

static int draw_weap_card(Rectangle r, int wid, int equipped, int can_afford, int show_price)
{
    Vector2 m = display_mouse();
    int hov = CheckCollisionPointRec(m, r);
    if (hov) preview_weap = wid;

    Color acc = equipped ? (Color){ 96, 232, 152, 255 }
              : (!can_afford ? (Color){ 176, 86, 86, 200 } : (Color){ 138, 178, 224, 220 });
    ui_slot(r, equipped || hov, acc);
    if (!can_afford) DrawRectangleRounded(r, 0.14f, 6, (Color){ 48, 22, 26, 95 });
    else if (equipped) DrawRectangleRounded(r, 0.14f, 6, (Color){ 44, 152, 92, 62 });
    DrawRectangleRounded((Rectangle){ r.x + ui_s(6.0f), r.y + ui_s(10.0f), ui_s(5.0f), r.height - ui_s(20.0f) }, 0.5f, 4, acc);

    const WeaponDef *wd = weapon_def(wid);
    ui_text_shadow(lang_weapon_name(wid), (int)(r.x + ui_s(14.0f)), (int)(r.y + ui_s(9.0f)), ui_fs(19), can_afford ? WHITE : GRAY);
    const char *ps = show_price ? TextFormat("$%d", wd->price) : "免费";
    Color pc = !can_afford ? (Color){ 235, 86, 86, 235 } : (Color){ 104, 242, 146, 255 };
    ui_text_shadow(ps, (int)(r.x + r.width - ui_measure(ps, ui_fs(17)) - ui_s(10.0f)), (int)(r.y + ui_s(10.0f)), ui_fs(17), pc);

    ui_text_shadow(TextFormat("头%d(盔%d) · 胸%d · 弹%d · +$%d",
                              wd->dmg_head, (int)(wd->dmg_head * 0.78f), wd->dmg_chest, wd->mag_size, wd->kill_reward),
                   (int)(r.x + ui_s(14.0f)), (int)(r.y + ui_s(38.0f)), ui_fs(15),
                   can_afford ? (Color){ 188, 206, 226, 240 } : (Color){ 130, 130, 140, 200 });
    return hov && can_afford && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

static void draw_weapon_inspector(Rectangle r, int wid, int optic_col, float t)
{
    ui_panel_titled(r, lang_weapon_name(wid), (Color){ 246, 192, 68, 255 });

    Rectangle vp = { r.x + ui_s(18.0f), r.y + ui_s(62.0f), r.width - ui_s(36.0f), ui_s(226.0f) };
    DrawRectangleRounded(vp, 0.05f, 6, (Color){ 10, 15, 24, 240 });
    DrawRectangleRoundedLinesEx(vp, 0.05f, 6, 1.2f, (Color){ 68, 96, 132, 175 });

    BeginScissorMode((int)vp.x, (int)vp.y, (int)vp.width, (int)vp.height);
    int sw = display_w(), sh = display_h();
    float cx_ndc = ((vp.x + vp.width * 0.5f) / (float)sw - 0.5f) * 2.0f;
    float cy_ndc = (0.5f - (vp.y + vp.height * 0.5f) / (float)sh) * 2.0f;
    float dist = 3.05f, fovy = 32.0f;
    float half_h = dist * tanf(fovy * 0.5f * 0.0174533f);
    float half_w = half_h * ((float)sw / (float)(sh > 0 ? sh : 1));
    Camera3D cam = { { -cx_ndc * half_w, -cy_ndc * half_h + 0.10f, dist }, { -cx_ndc * half_w, -cy_ndc * half_h, 0.0f }, { 0, 1, 0 }, fovy, CAMERA_PERSPECTIVE };
    BeginMode3D(cam);
    rlPushMatrix(); rlRotatef(t * 36.0f + 34.0f, 0, 1, 0); rlRotatef(10.0f, 1, 0, 0);
    GunAnimState ga = { 0 }; ga.optic_color = optic_col;
    WeapCat cat = weapon_category(wid);
    float sc = (cat == WCAT_SNIPER) ? 0.42f : (cat == WCAT_PISTOL ? 0.90f : 0.58f);
    gun_draw_model(wid, &ga, sc, WHITE);
    rlPopMatrix();
    EndMode3D();
    EndScissorMode();

    const WeaponDef *wd = weapon_def(wid);
    float sx = r.x + ui_s(22.0f), sb = r.width - ui_s(44.0f), sy = vp.y + vp.height + ui_s(14.0f), st = ui_s(50.0f);
    int helm_hs = (int)(wd->dmg_head * 0.78f);
    ui_stat_bar((Rectangle){ sx, sy + 0 * st, sb, ui_s(40.0f) }, "头部伤害 (有盔 / 无盔)",
                (float)(helm_hs > 120 ? 120 : helm_hs) / 120.0f,
                TextFormat("%d / %d", helm_hs, wd->dmg_head), helm_hs >= 100 ? GOLD : (Color){ 244, 128, 86, 255 });
    ui_stat_bar((Rectangle){ sx, sy + 1 * st, sb, ui_s(40.0f) }, "躯干伤害 (胸 / 腹)",
                (float)wd->dmg_chest / 100.0f, TextFormat("%d / %d", wd->dmg_chest, wd->dmg_stomach), (Color){ 72, 198, 255, 255 });
    float rpm = wd->fire_interval > 0.01f ? 60.0f / wd->fire_interval : 0.0f;
    ui_stat_bar((Rectangle){ sx, sy + 2 * st, sb, ui_s(40.0f) }, "射速 / 击杀赏金",
                rpm / 900.0f, TextFormat("%.0f RPM · +$%d", rpm, wd->kill_reward), (Color){ 88, 224, 148, 255 });
    float acc = 1.0f - (wd->spread_stand / 0.06f);
    if (cat == WCAT_SNIPER) acc = 0.99f;
    if (acc < 0.25f) acc = 0.25f;
    ui_stat_bar((Rectangle){ sx, sy + 3 * st, sb, ui_s(40.0f) }, "急停精度与瞄具",
                acc, wd->optic == OPTIC_SNIPER ? "4x/8x 狙击倍镜" : "超细3D微红点瞄具", (Color){ 162, 146, 255, 255 });
    ui_text_shadow(lang_weapon_desc(wid), (int)sx, (int)(sy + 4 * st + ui_s(6.0f)), ui_fs(15), (Color){ 198, 218, 240, 245 });
}

MenuAction ui_draw_buy(UiScreen *scr, ClientConfig *cfg, const ClientWorld *w, UiScreen ret_scr)
{
    int sw = display_w(), sh = display_h();
    if (ret_scr == SCR_MAIN) panorama_draw((float)GetTime(), 72.0f);
    else DrawRectangle(0, 0, sw, sh, (Color){ 8, 12, 20, 196 });

    float pw = ui_s(1580.0f), ph = ui_s(840.0f);
    if (pw > sw - ui_s(40.0f)) pw = sw - ui_s(40.0f);
    if (ph > sh - ui_s(40.0f)) ph = sh - ui_s(40.0f);
    Rectangle box = { (sw - pw) * 0.5f, (sh - ph) * 0.5f, pw, ph };
    ui_panel_titled(box, "CS2 全系列军械库商店 [B]  (34 把枪械 + 护甲 + 投掷物)", (Color){ 246, 192, 68, 255 });

    int in_defuse = (w && w->online && w->game_mode == MODE_DEFUSE);
    int money = w ? w->money : 16000;
    int can_buy = (!in_defuse) || (w->buy_time > 0.0f && w->in_buy_zone);
    const char *st_txt = in_defuse
        ? (can_buy ? TextFormat("当前资金 $%d  |  护甲 %d%s  |  购买倒计时 %.0fs", money, w->armor, w->helmet ? "+头盔" : "", w->buy_time)
                   : TextFormat("当前资金 $%d · 不在购买时间或出生点购买区", money))
        : "Aim_Botz 练枪靶场 / 军械预览 · 全部 34 把 CS2 枪械免费秒换";
    ui_text_shadow(st_txt, (int)(box.x + ui_s(26.0f)), (int)(box.y + ui_s(62.0f)), ui_fs(19),
                   can_buy ? (Color){ 96, 244, 154, 255 } : (Color){ 255, 168, 92, 255 });

    float gx0 = box.x + ui_s(24.0f), right_w = ui_s(460.0f), left_w = pw - right_w - ui_s(66.0f);
    static const char *TABS[5] = { "手枪 (10)", "冲锋枪 (7)", "重型武器 (6)", "步枪与狙击 (11)", "护甲与投掷物" };
    float tw = (left_w - ui_s(40.0f)) / 5.0f;
    for (int i = 0; i < 5; i++)
        if (ui_tab((Rectangle){ gx0 + i * (tw + ui_s(10.0f)), box.y + ui_s(98.0f), tw, ui_s(44.0f) }, TABS[i], buy_tab == i))
            { buy_tab = i; audio_play(SFX_CLICK, 0.45f); }

    MenuAction act = ACT_NONE;
    float gy0 = box.y + ui_s(160.0f);
    if (buy_tab < 4) {
        int start = (buy_tab == 0) ? WEAP_GLOCK : (buy_tab == 1 ? WEAP_MAC10 : (buy_tab == 2 ? WEAP_NOVA : WEAP_GALIL));
        int end   = (buy_tab == 0) ? WEAP_R8    : (buy_tab == 1 ? WEAP_BIZON : (buy_tab == 2 ? WEAP_NEGEV : WEAP_SCAR20));
        int cols = 2; float cw = (left_w - ui_s(16.0f)) / (float)cols, ch = ui_s(72.0f), gap = ui_s(12.0f);
        for (int wid = start; wid <= end; wid++) {
            int k = wid - start;
            Rectangle cr = { gx0 + (k % cols) * (cw + ui_s(16.0f)), gy0 + (k / cols) * (ch + gap), cw, ch };
            int eq = (w && (w->online || w->players[0].active))
                   ? ((buy_tab == 0 ? w->local.secondary_weap : w->local.primary_weap) == wid)
                   : ((buy_tab == 0 ? cfg->secondary_weap : cfg->primary_weap) == wid);
            int afford = (!in_defuse) || (can_buy && money >= weapon_def(wid)->price);
            if (draw_weap_card(cr, wid, eq, afford, in_defuse)) {
                preview_weap = wid; audio_play(SFX_CLICK, 0.65f);
                if (buy_tab == 0) cfg->secondary_weap = wid; else cfg->primary_weap = wid;
                cfg->pending_buy_item = (uint8_t)wid; act = ACT_APPLY_LOADOUT;
            }
        }
    } else {
        static const uint8_t G_IDS[6] = { BUY_KEVLAR, BUY_HELMET, BUY_HE, BUY_FLASH, BUY_SMOKE, BUY_MOLOTOV };
        static const int     G_PRC[6] = { 650, 1000, 300, 200, 300, 400 };
        static const char   *G_NAM[6] = {
            "防弹衣 (Kevlar)  $650", "防弹衣+头盔  $1000",
            "[5] 高爆手雷 (HE)  $300", "[6] 闪光弹 (Flash)  $200",
            "[7] 烟雾弹 (Smoke)  $300", "[8] 燃烧瓶 (Molotov)  $400"
        };
        for (int i = 0; i < 6; i++) {
            int ok = (!in_defuse) || (can_buy && money >= G_PRC[i]);
            Color col = ok ? (i < 2 ? (Color){ 72, 198, 255, 255 } : (i == 5 ? (Color){ 255, 118, 44, 255 } : GOLD))
                           : (Color){ 90, 90, 98, 180 };
            if (ui_button((Rectangle){ gx0, gy0 + i * ui_s(64.0f), left_w, ui_s(54.0f) }, G_NAM[i], col) && ok) {
                audio_play(SFX_CLICK, 0.65f); cfg->pending_buy_item = G_IDS[i]; act = ACT_APPLY_LOADOUT;
            }
        }
        ui_text_shadow("CS2 投掷物规则: 每回合总计上限 4 颗 · 闪光最多 2 颗 · 高爆/烟雾/燃烧瓶各最多 1 颗",
                       (int)(gx0 + ui_s(6.0f)), (int)(gy0 + 6 * ui_s(64.0f) + ui_s(12.0f)), ui_fs(17), (Color){ 162, 224, 255, 240 });
    }

    Rectangle cur_box = { gx0, box.y + ph - ui_s(102.0f), left_w, ui_s(52.0f) };
    ui_panel(cur_box);
    ui_text_shadow(TextFormat("持有: 甲%d%s | [5]雷:%d [6]闪:%d [7]烟:%d [8]火:%d (%d/4) | [1]%s [2]%s",
                              w ? w->armor : 0, (w && w->helmet) ? "+盔" : "",
                              w ? w->nades_inv[0] : 0, w ? w->nades_inv[1] : 0, w ? w->nades_inv[2] : 0, w ? w->nades_inv[3] : 0,
                              w ? (w->nades_inv[0] + w->nades_inv[1] + w->nades_inv[2] + w->nades_inv[3]) : 0,
                              weapon_def(cfg->primary_weap)->code, weapon_def(cfg->secondary_weap)->code),
                   (int)(cur_box.x + ui_s(16.0f)), (int)(cur_box.y + ui_s(15.0f)), ui_fs(17), WHITE);

    draw_weapon_inspector((Rectangle){ gx0 + left_w + ui_s(20.0f), box.y + ui_s(98.0f), right_w, ph - ui_s(200.0f) },
                          preview_weap, cfg->optic_color, (float)GetTime());

    if (ui_button((Rectangle){ box.x + pw - ui_s(276.0f), box.y + ph - ui_s(72.0f), ui_s(250.0f), ui_s(52.0f) },
                  ret_scr == SCR_MAIN ? L(STR_BTN_BACK) : L(STR_BTN_RESUME), (Color){ 68, 212, 128, 255 })) {
        audio_play(SFX_CLICK, 0.55f); *scr = ret_scr;
        return ret_scr == SCR_MAIN ? ACT_SAVE_SETTINGS : ACT_RESUME;
    }
    return act;
}
