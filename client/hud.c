#include "hud.h"

#include <math.h>
#include <stdio.h>
#include "raylib.h"
#include "rlgl.h"
#include "avatar.h"
#include "display.h"
#include "font_ui.h"
#include "hud_icons.h"
#include "hud_optics.h"
#include "lang.h"
#include "net_client.h"
#include "spectator.h"
#include "textures.h"
#include "ui_core.h"
#include "weapons.h"

static void xh_rect(int x, int y, int w, int h, Color col, int outline)
{
    if (outline > 0) DrawRectangle(x - outline, y - outline, w + outline * 2, h + outline * 2, (Color){ 0, 0, 0, col.a });
    DrawRectangle(x, y, w, h, col);
}

void hud_draw_crosshair(int cx, int cy, const CrosshairCfg *xh, int dyn_gap)
{
    Color col = { (unsigned char)xh->r, (unsigned char)xh->g, (unsigned char)xh->b, (unsigned char)xh->a };
    int g = xh->gap + (xh->style == 1 ? dyn_gap : 0);
    if (g < 0) g = 0;
    int t = xh->thick < 1 ? 1 : xh->thick, ht = t / 2;
    if (xh->style != 2 && xh->len > 0) {
        if (!xh->tshape) xh_rect(cx - ht, cy - g - xh->len, t, xh->len, col, xh->outline);
        xh_rect(cx - ht, cy + g, t, xh->len, col, xh->outline);
        xh_rect(cx - g - xh->len, cy - ht, xh->len, t, col, xh->outline);
        xh_rect(cx + g, cy - ht, xh->len, t, col, xh->outline);
    }
    if (xh->dot || xh->style == 2 || xh->style == 3) {
        int ds = t < 2 ? 2 : t;
        xh_rect(cx - ds / 2, cy - ds / 2, ds, ds, col, xh->outline);
    }
}

static void draw_cs2_top_bar(const ClientWorld *w, const ClientConfig *cfg, int cx)
{
    int tfs = ui_fs(24);
    if (!w->online) {
        static const char *DSTR[3] = { "近", "中", "远" };
        int hs_pct = w->botz_kills > 0 ? (w->botz_hs * 100 / w->botz_kills) : 0;
        const char *txt = (w->map.index == 1)
            ? TextFormat("Aim_Botz | 击杀 %d · 爆头率 %d%%  [K]移动:%s  [L]护甲:%s  [J]距离:%s",
                         w->botz_kills, hs_pct, w->botz_move ? "开" : "关", w->botz_armor ? "开" : "关", DSTR[w->botz_dist_idx % 3])
            : L(STR_HUD_SOLO);
        int tw = ui_measure(txt, ui_fs(19));
        Rectangle b = { (float)(cx - tw / 2 - 20), ui_s(14.0f), (float)(tw + 40), ui_s(42.0f) };
        ui_panel(b);
        ui_text_shadow(txt, cx - tw / 2, (int)(b.y + (b.height - ui_fs(19)) * 0.5f), ui_fs(19), GOLD);
        return;
    }

    int sec = (int)(w->time_left > 0.0f ? w->time_left : 0.0f);
    float bw = ui_s(258.0f), bh = ui_s(52.0f), side = ui_s(66.0f), y0 = ui_s(14.0f);
    Rectangle bar = { cx - bw * 0.5f, y0, bw, bh };
    ui_pill(bar, (Color){ 242, 238, 250, 240 });
    DrawRectangleRounded((Rectangle){ bar.x + 6, bar.y + 6, side - 4, bh - 12 }, 0.25f, 4, (Color){ 186, 62, 54, 224 });
    DrawRectangleRounded((Rectangle){ bar.x + bw - side - 2, bar.y + 6, side - 4, bh - 12 }, 0.25f, 4, (Color){ 52, 114, 186, 224 });
    const char *st = TextFormat("%d", w->score_t), *sc = TextFormat("%d", w->score_ct);
    ui_text_shadow(st, (int)(bar.x + (side - ui_measure(st, tfs)) * 0.5f), (int)(bar.y + (bh - tfs) * 0.5f), tfs, WHITE);
    ui_text_shadow(sc, (int)(bar.x + bw - side + (side - ui_measure(sc, tfs)) * 0.5f), (int)(bar.y + (bh - tfs) * 0.5f), tfs, WHITE);
    const char *tm = (w->bomb_state == BOMB_PLANTED) ? TextFormat("C4 %.0fs", w->bomb_timer) : TextFormat("%02d:%02d", sec / 60, sec % 60);
    ui_text_shadow(tm, cx - ui_measure(tm, ui_fs(22)) / 2, (int)(bar.y + (bh - ui_fs(22)) * 0.5f), ui_fs(22),
                   w->bomb_state == BOMB_PLANTED ? (Color){ 255, 72, 64, 255 } : WHITE);

    // CS2-style team player avatars flanking the center score bar!
    float asz = ui_s(46.0f), agap = ui_s(5.0f);
    int tn = 0, ctn = 0;
    for (int i = 0; i < MAX_PLAYERS; i++) {
        const ViewPlayer *p = &w->players[i];
        if (!p->active) continue;
        int is_me = (i == w->my_id);
        int is_t = (p->team == TEAM_T);
        int slot = is_t ? tn++ : ctn++;
        if (slot >= 5) continue;
        float ax = is_t ? (bar.x - ui_s(8.0f) - (slot + 1) * asz - slot * agap)
                        : (bar.x + bw + ui_s(8.0f) + slot * (asz + agap));
        Rectangle ar = { ax, y0 + ui_s(2.0f), asz, asz };
        avatar_draw(is_me ? cfg->name : p->name, is_me, cfg->avatar_style, ar, !p->alive);
        if (p->alive) {
            float hp_r = (float)p->hp / (float)PLAYER_MAX_HP;
            Color hpc = p->hp > 50 ? (Color){ 72, 232, 128, 255 } : (p->hp > 25 ? ORANGE : RED);
            DrawRectangle((int)ar.x, (int)(ar.y + ar.height - 4), (int)(ar.width * hp_r), 4, hpc);
            if (p->has_bomb) DrawRectangle((int)(ar.x + ar.width - 10), (int)ar.y + 2, 8, 8, GOLD);
        }
    }
}

static void draw_telemetry_pills(const ClientWorld *w, const ClientConfig *cfg, int sw)
{
    if (!cfg->show_fps && !cfg->show_ping && !cfg->show_tick) return;
    char buf[96] = { 0 }; int len = 0;
    const NetStats *ns = net_stats();
    if (cfg->show_fps)  len += snprintf(buf + len, sizeof buf - (size_t)len, "FPS %d", GetFPS());
    if (cfg->show_ping) len += snprintf(buf + len, sizeof buf - (size_t)len, "%s%dms", len ? "  |  " : "", w->online ? ns->ping_ms : 0);
    if (cfg->show_tick) len += snprintf(buf + len, sizeof buf - (size_t)len, "%s%d tick", len ? "  |  " : "", w->online ? (int)w->server_tick_rate : 30);
    int fsz = ui_fs(16), tw = ui_measure(buf, fsz);
    Rectangle pr = { (float)(sw - tw - ui_s(62.0f)), ui_s(14.0f), (float)(tw + ui_s(44.0f)), ui_s(34.0f) };
    ui_pill(pr, (Color){ 238, 242, 250, 225 });
    ui_text_shadow(buf, (int)(pr.x + (pr.width - tw) * 0.5f), (int)(pr.y + (pr.height - fsz) * 0.5f), fsz, (Color){ 152, 244, 192, 255 });
}

// Minimalist bottom-right icon-only weapon & utility stack (ZERO text weapon names — pure silhouettes!)
static void draw_slot_stack_br(const ClientWorld *w, int sw, int sh, float ammo_top_y)
{
    const int ids[4] = { w->local.primary_weap, w->local.secondary_weap, WEAP_KNIFE, WEAP_C4 };
    const char *keys[4] = { "1", "2", "3", "4" };
    int count = (w->game_mode == MODE_DEFUSE && w->has_bomb) ? 4 : 3;
    float rw = ui_s(154.0f), rh = ui_s(42.0f), gap = ui_s(6.0f), rx = sw - rw - ui_s(22.0f);

    float y = ammo_top_y - gap - rh;
    // Bottom-most row above ammo: 4 utility grenade icon slots [5][6][7][8]
    float uw = (rw - gap * 3.0f) / 4.0f, uh = ui_s(38.0f);
    for (int i = 0; i < 4; i++) {
        Rectangle ur = { rx + i * (uw + gap), y + (rh - uh), uw, uh };
        int cnt = w->nades_inv[i];
        ui_slot(ur, w->held_nade == i, i == 3 ? ORANGE : (Color){ 152, 224, 255, 255 });
        Color ic = cnt > 0 ? (i == 3 ? (Color){ 255, 162, 74, 240 } : (Color){ 226, 236, 248, 240 })
                           : (Color){ 126, 134, 146, 100 };
        hud_draw_nade_icon(i, ur, ic);
        ui_text_shadow(TextFormat("%d", 5 + i), (int)(ur.x + ui_s(4.0f)), (int)(ur.y + ui_s(2.0f)), ui_fs(11), GOLD);
        if (cnt > 0)
            ui_text_shadow(TextFormat("%d", cnt), (int)(ur.x + ur.width - ui_s(11.0f)), (int)(ur.y + ur.height - ui_s(14.0f)), ui_fs(12), WHITE);
    }
    y -= (uh + gap);
    for (int i = count - 1; i >= 0; i--) {
        int has_it = (ids[i] != 255), active = has_it && w->held_nade < 0 && (w->local.weapon == ids[i]);
        Rectangle r = { rx, y, rw, rh };
        ui_slot(r, active, i == 3 ? GOLD : (Color){ 152, 224, 255, 255 });
        ui_text_shadow(keys[i], (int)(r.x + ui_s(9.0f)), (int)(r.y + ui_s(6.0f)), ui_fs(13), active ? (Color){ 255, 232, 118, 255 } : (Color){ 208, 216, 230, 215 });
        if (has_it) {
            Color ic = active ? WHITE : (Color){ 208, 214, 224, 185 };
            hud_draw_weapon_icon(ids[i], r, ic);
        }
        y -= (rh + gap);
    }
    (void)sh;
}

static void draw_scoreboard(const ClientWorld *w, const ClientConfig *cfg, int sw, int sh)
{
    float bw = ui_s(820.0f), bh = ui_s(500.0f);
    Rectangle panel = { (sw - bw) * 0.5f, (sh - bh) * 0.5f, bw, bh };
    ui_panel_titled(panel, TextFormat("%s  |  %s  (%d : %d)", L(STR_HUD_SCORE_HDR), lang_map_name(w->map.index), w->score_t, w->score_ct), GOLD);
    int hfs = ui_fs(20), yh = (int)(panel.y + ui_s(62.0f));
    ui_text_shadow(L(STR_HUD_PLAYER), (int)(panel.x + ui_s(66.0f)), yh, hfs, LIGHTGRAY);
    ui_text_shadow(L(STR_HUD_TEAM),   (int)(panel.x + ui_s(430.0f)), yh, hfs, LIGHTGRAY);
    ui_text_shadow(L(STR_HUD_KILLS),  (int)(panel.x + ui_s(610.0f)), yh, hfs, LIGHTGRAY);
    ui_text_shadow(L(STR_HUD_DEATHS), (int)(panel.x + ui_s(710.0f)), yh, hfs, LIGHTGRAY);

    int order[MAX_PLAYERS], n = 0;
    for (int i = 0; i < MAX_PLAYERS; i++) if (w->players[i].active) order[n++] = i;
    for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++)
        if (w->players[order[j]].kills > w->players[order[i]].kills) { int t = order[i]; order[i] = order[j]; order[j] = t; }
    int rfs = ui_fs(21); float row_h = ui_s(38.0f);
    for (int i = 0; i < n; i++) {
        int id = order[i]; const ViewPlayer *p = &w->players[id];
        float ry = panel.y + ui_s(96.0f) + i * row_h;
        if (id == w->my_id) DrawRectangle((int)(panel.x + ui_s(16.0f)), (int)ry - 2, (int)(bw - ui_s(32.0f)), (int)row_h - 4, (Color){ 48, 92, 148, 130 });
        avatar_draw(id == w->my_id ? cfg->name : p->name, id == w->my_id, cfg->avatar_style, (Rectangle){ panel.x + ui_s(26.0f), ry + 1, ui_s(30.0f), ui_s(30.0f) }, !p->alive);
        Color tc = (w->game_mode == MODE_FFA) ? WHITE : (p->team == TEAM_T ? (Color){ 255, 134, 118, 255 } : (Color){ 110, 204, 255, 255 });
        ui_text_shadow(p->name, (int)(panel.x + ui_s(66.0f)), (int)ry + 4, rfs, id == w->my_id ? YELLOW : tc);
        ui_text_shadow(w->game_mode == MODE_FFA ? "FFA" : (p->team == TEAM_T ? "T" : "CT"), (int)(panel.x + ui_s(434.0f)), (int)ry + 4, rfs, tc);
        ui_text_shadow(TextFormat("%d", p->kills), (int)(panel.x + ui_s(614.0f)), (int)ry + 4, rfs, GREEN);
        ui_text_shadow(TextFormat("%d", p->deaths), (int)(panel.x + ui_s(714.0f)), (int)ry + 4, rfs, LIGHTGRAY);
    }
}

void hud_draw(const ClientWorld *w, const ClientConfig *cfg, int show_debug, int show_scoreboard)
{
    int sw = display_w(), sh = display_h(), cx = sw / 2, cy = sh / 2;
    const WeaponDef *wd = weapon_def(w->local.weapon);
    rlDrawRenderBatchActive(); rlDisableDepthTest(); rlDisableDepthMask();

    if (w->local.alive && w->scope_stage > 0 && wd->optic == OPTIC_SNIPER && !w->reloading)
        hud_draw_sniper_scope(sw, sh, w->scope_stage, w->sway_x, w->sway_y);
    if (w->flash_blind > 0.01f)
        DrawRectangle(0, 0, sw, sh, (Color){ 255, 255, 255, (unsigned char)((w->flash_blind > 1.0f ? 1.0f : w->flash_blind) * 245.0f) });
    if (w->hurt_t > 0.0f) {
        float a = fminf(190.0f, w->hurt_t * (w->flinch_hs ? 340.0f : 230.0f));
        DrawRectangleLinesEx((Rectangle){ 0, 0, (float)sw, (float)sh }, w->flinch_hs ? ui_s(26.0f) : ui_s(14.0f), (Color){ 235, 32, 32, (unsigned char)a });
        float deg = -proto_wrap_angle(w->flinch_dir_yaw - w->cam_yaw) * 57.29578f - 90.0f;
        DrawRing((Vector2){ (float)cx, (float)cy }, ui_s(92.0f), ui_s(102.0f), deg - 24.0f, deg + 24.0f, 12, (Color){ 255, 52, 48, (unsigned char)a });
    }
    if (w->local.alive && w->match_state == MATCH_PLAYING && w->ads_blend < 0.35f && !(wd->optic == OPTIC_SNIPER && w->scope_stage > 0 && !w->reloading)) {
        if (w->local.weapon == WEAP_KNIFE || w->local.weapon == WEAP_C4) {
            DrawCircle(cx, cy, ui_s(3.2f), WHITE); DrawCircleLines(cx, cy, ui_s(4.2f), BLACK);
        } else {
            float hspd = sqrtf(w->local.vx * w->local.vx + w->local.vz * w->local.vz);
            float sp = weapon_spread_now(w->local.weapon, hspd, w->local.on_ground, w->local.crouched, 0);
            hud_draw_crosshair(cx, cy, &cfg->xh, (int)((sp * 420.0f + w->recoil * 12.0f) * display_ui_scale()));
        }
    }
    if (w->hit_t > 0.0f) {
        Color hc = w->hit_hs ? GOLD : (Color){ 255, 76, 70, 255 };
        float o0 = ui_s(6.0f), o1 = ui_s(w->hit_hs ? 17.0f : 13.0f), tk = w->hit_hs ? 2.8f : 2.0f;
        DrawLineEx((Vector2){ cx - o1, cy - o1 }, (Vector2){ cx - o0, cy - o0 }, tk, hc);
        DrawLineEx((Vector2){ cx + o1, cy - o1 }, (Vector2){ cx + o0, cy - o0 }, tk, hc);
        DrawLineEx((Vector2){ cx - o1, cy + o1 }, (Vector2){ cx - o0, cy + o0 }, tk, hc);
        DrawLineEx((Vector2){ cx + o1, cy + o1 }, (Vector2){ cx + o0, cy + o0 }, tk, hc);
    }

    hud_draw_radar(w, (int)ui_s(18.0f), (int)ui_s(18.0f), (int)ui_s(205.0f));
    draw_cs2_top_bar(w, cfg, cx);
    draw_telemetry_pills(w, cfg, sw);

    if (w->online && w->local.alive && w->spawn_prot_t > 0.05f) {
        const char *pt = TextFormat("出生无敌保护 %.1fs · 开火解除 · [B] 可选枪", w->spawn_prot_t);
        int pfs = ui_fs(18), ptw = ui_measure(pt, pfs);
        Rectangle pr = { (float)(cx - ptw / 2 - 16), ui_s(72.0f), (float)(ptw + 32), ui_s(30.0f) };
        DrawRectangleRounded(pr, 0.25f, 4, (Color){ 18, 42, 74, 218 });
        DrawRectangleRoundedLinesEx(pr, 0.25f, 4, 1.2f, (Color){ 96, 204, 255, 235 });
        ui_text_shadow(pt, cx - ptw / 2, (int)(pr.y + (pr.height - pfs) * 0.5f), pfs, (Color){ 162, 236, 255, 255 });
    } else if (w->online && w->game_mode == MODE_DEFUSE && w->local.alive && w->buy_time > 0.0f && w->in_buy_zone) {
        const char *bt = TextFormat("购买阶段 %.0fs · [B] 商店 · $%d", w->buy_time, w->money);
        int bfs = ui_fs(18), btw = ui_measure(bt, bfs);
        Rectangle br = { (float)(cx - btw / 2 - 16), ui_s(72.0f), (float)(btw + 32), ui_s(30.0f) };
        DrawRectangleRounded(br, 0.25f, 4, (Color){ 16, 42, 34, 212 });
        DrawRectangleRoundedLinesEx(br, 0.25f, 4, 1.2f, (Color){ 78, 224, 138, 220 });
        ui_text_shadow(bt, cx - btw / 2, (int)(br.y + (br.height - bfs) * 0.5f), bfs, (Color){ 146, 255, 186, 255 });
    }
    if (w->banner_t > 0.0f && w->banner_text[0]) {
        int bfs = ui_fs(32), bw = ui_measure(w->banner_text, bfs);
        Rectangle br = { (float)(cx - bw / 2 - 28), ui_s(118.0f), (float)(bw + 56), ui_s(52.0f) };
        ui_panel(br); ui_text_shadow(w->banner_text, cx - bw / 2, (int)(br.y + (br.height - bfs) * 0.5f), bfs, GOLD);
    }
    if (w->online && w->game_mode == MODE_DEFUSE && w->round_phase == RPHASE_LIVE && w->local.alive) {
        int hfs = ui_fs(22);
        if (w->has_bomb && map_in_bomb_site(&w->map, w->local.x, w->local.y, w->local.z) >= 0)
            ui_text_shadow(L(STR_HUD_PLANT_HINT), cx - ui_measure(L(STR_HUD_PLANT_HINT), hfs) / 2, cy + (int)ui_s(64.0f), hfs, GOLD);
        else if (w->my_team == TEAM_CT && w->bomb_state == BOMB_PLANTED && (w->local.x - w->bomb_x)*(w->local.x - w->bomb_x) + (w->local.z - w->bomb_z)*(w->local.z - w->bomb_z) < 4.8f)
            ui_text_shadow(L(STR_HUD_DEFUSE_HINT), cx - ui_measure(L(STR_HUD_DEFUSE_HINT), hfs) / 2, cy + (int)ui_s(64.0f), hfs, SKYBLUE);
        if (w->action_prog > 0) {
            Rectangle pr = { cx - ui_s(140.0f), cy + ui_s(102.0f), ui_s(280.0f), ui_s(20.0f) };
            DrawRectangleRounded(pr, 0.3f, 4, (Color){ 12, 16, 24, 228 });
            DrawRectangleRounded((Rectangle){ pr.x + 2, pr.y + 2, (pr.width - 4) * (w->action_prog / 255.0f), pr.height - 4 }, 0.3f, 4, GOLD);
            DrawRectangleRoundedLinesEx(pr, 0.3f, 4, 1.5f, WHITE);
        }
    }

    int kfs = ui_fs(16);
    for (int i = 0; i < w->feed_count; i++) {
        int fw = ui_measure(w->feed[i].text, kfs);
        Rectangle kr = { (float)(sw - fw - 34), ui_s(50.0f) + i * ui_s(28.0f), (float)(fw + 20), ui_s(24.0f) };
        DrawRectangleRounded(kr, 0.18f, 4, (Color){ 12, 16, 24, 198 });
        ui_text_shadow(w->feed[i].text, (int)kr.x + 10, (int)(kr.y + (kr.height - kfs) * 0.5f), kfs, WHITE);
    }

    if (w->spec_active) {
        spectator_draw_hud(w, cfg);
    } else {
        // Lower-opacity translucent CozyUI+ HP/Armor/Money pill (clean & unobstructed!)
        Rectangle hp_box = { ui_s(22.0f), sh - ui_s(88.0f), ui_s(318.0f), ui_s(66.0f) };
        ui_pill(hp_box, (Color){ 242, 240, 250, 142 });
        Color hp_col = w->local.hp > 50 ? (Color){ 72, 226, 122, 230 } : (w->local.hp > 25 ? ORANGE : RED);
        ui_text_shadow(TextFormat("%d", w->local.hp), (int)(hp_box.x + ui_s(16.0f)), (int)(hp_box.y + ui_s(16.0f)), ui_fs(32), WHITE);
        Rectangle hbar = { hp_box.x + ui_s(84.0f), hp_box.y + ui_s(14.0f), ui_s(120.0f), ui_s(14.0f) };
        DrawRectangleRounded(hbar, 0.35f, 4, (Color){ 24, 30, 40, 165 });
        DrawRectangleRounded((Rectangle){ hbar.x, hbar.y, hbar.width * ((float)w->local.hp / PLAYER_MAX_HP), hbar.height }, 0.35f, 4, hp_col);
        ui_text_shadow(TextFormat("护甲 %d%s", w->armor, w->helmet ? "+盔" : ""), (int)(hp_box.x + ui_s(84.0f)), (int)(hp_box.y + ui_s(36.0f)), ui_fs(15), w->armor > 0 ? (Color){ 126, 212, 255, 245 } : GRAY);
        ui_text_shadow(TextFormat("$%d", w->money), (int)(hp_box.x + ui_s(214.0f)), (int)(hp_box.y + ui_s(20.0f)), ui_fs(23), (Color){ 106, 244, 146, 245 });
        if (w->has_bomb) ui_text_shadow(L(STR_HUD_CARRYING_BOMB), (int)hp_box.x, (int)(hp_box.y - ui_fs(19) - ui_s(10.0f)), ui_fs(19), GOLD);

        Rectangle am_box = { sw - ui_s(210.0f), sh - ui_s(84.0f), ui_s(188.0f), ui_s(62.0f) };
        ui_pill(am_box, (Color){ 242, 240, 250, 158 });
        if (w->local.weapon == WEAP_KNIFE || w->local.weapon == WEAP_C4)
            ui_text_shadow(w->local.weapon == WEAP_C4 ? "C4" : "[F]", (int)(am_box.x + ui_s(20.0f)), (int)(am_box.y + ui_s(16.0f)), ui_fs(26), GOLD);
        else if (w->reloading) {
            ui_text_shadow(L(STR_HUD_RELOAD), (int)(am_box.x + ui_s(18.0f)), (int)(am_box.y + ui_s(18.0f)), ui_fs(22), YELLOW);
            DrawRectangle((int)(am_box.x + ui_s(14.0f)), (int)(am_box.y + am_box.height - 6), (int)((am_box.width - ui_s(28.0f)) * w->reload_t), 3, YELLOW);
        } else
            ui_text_shadow(TextFormat("%d / %d", w->local.ammo[w->local.weapon], w->local.reserve[w->local.weapon]), (int)(am_box.x + ui_s(22.0f)), (int)(am_box.y + ui_s(16.0f)), ui_fs(28), WHITE);
        draw_slot_stack_br(w, sw, sh, am_box.y);
    }
    if (show_debug) {
        const NetStats *ns = net_stats();
        Rectangle db = { ui_s(18.0f), ui_s(234.0f), ui_s(350.0f), ui_s(108.0f) };
        ui_panel(db); int df = ui_fs(16);
        ui_text_shadow(TextFormat("FPS: %d  Ping: %dms  Tex: %dx%s", GetFPS(), ns->ping_ms, textures_resolution(), cfg->quality == 3 ? "(极高)" : ""), (int)db.x + 12, (int)db.y + 10, df, GREEN);
        ui_text_shadow(TextFormat("RX:%.1f TX:%.1f KB/s", ns->rx_kbps, ns->tx_kbps), (int)db.x + 12, (int)db.y + 34, df, SKYBLUE);
        ui_text_shadow(TextFormat("Err:%.3fm  Tick:%u (%dHz)", w->recon_err_m, w->server_tick, (int)w->server_tick_rate), (int)db.x + 12, (int)db.y + 58, df, YELLOW);
        ui_text_shadow(TextFormat("NetSim(F4): %dms/%d%%  F11 Fullscreen", ns->sim_lag_ms, ns->sim_loss_pct), (int)db.x + 12, (int)db.y + 82, df, LIGHTGRAY);
    }
    if (show_scoreboard || w->match_state == MATCH_INTERMISSION) draw_scoreboard(w, cfg, sw, sh);
}
