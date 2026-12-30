#include "ui_core.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include "audio.h"
#include "display.h"
#include "font_ui.h"

static Texture2D tx_panel, tx_btn, tx_btn_hov, tx_btn_dis;
static Texture2D tx_slider, tx_slider_hov, tx_knob, tx_knob_hov;
static Texture2D tx_field, tx_field_hov, tx_tip_bg, tx_tip_frm;
static Texture2D tx_slot, tx_hotbar_sel, tx_logo;
static int ui_ready = 0;
static unsigned int last_hov_id = 0, cur_hov_id = 0;
static double last_hov_snd_t = -1.0;

void ui_core_begin_frame(void)
{
    last_hov_id = cur_hov_id;
    cur_hov_id = 0;
}

static void track_hover(Rectangle r, int is_hov)
{
    if (!is_hov) return;
    unsigned int id = ((unsigned int)(int)r.x * 73856093u) ^ ((unsigned int)(int)r.y * 19349663u) ^ ((unsigned int)(int)r.width * 83492791u);
    id = id ? id : 1u;
    cur_hov_id = id;
    double now = GetTime();
    if (id != last_hov_id && now - last_hov_snd_t >= 0.14) {
        audio_play(SFX_UI_HOVER, 0.12f);
        last_hov_snd_t = now;
        last_hov_id = id;
    }
}

static Texture2D load_ui_tex(const char *rel)
{
    const char *pf[3] = { "assets/ui/", "../assets/ui/", "../../assets/ui/" };
    char p[196];
    for (int i = 0; i < 3; i++) {
        snprintf(p, sizeof p, "%s%s", pf[i], rel);
        if (FileExists(p)) {
            Texture2D t = LoadTexture(p);
            if (t.id > 0) SetTextureFilter(t, TEXTURE_FILTER_BILINEAR);
            return t;
        }
    }
    return (Texture2D){ 0 };
}

void ui_core_init(void)
{
    if (ui_ready) return;
    tx_panel      = load_ui_tex("cozy/panel_light.png");
    tx_btn        = load_ui_tex("cozy/btn_dark.png");
    tx_btn_hov    = load_ui_tex("cozy/btn_hov.png");
    tx_btn_dis    = load_ui_tex("cozy/btn_dis.png");
    tx_slider     = load_ui_tex("cozy/slider.png");
    tx_slider_hov = load_ui_tex("cozy/slider_hov.png");
    tx_knob       = load_ui_tex("cozy/slider_knob.png");
    tx_knob_hov   = load_ui_tex("cozy/slider_knob_hov.png");
    tx_field      = load_ui_tex("cozy/field.png");
    tx_field_hov  = load_ui_tex("cozy/field_hov.png");
    tx_tip_bg     = load_ui_tex("cozy/tip_bg.png");
    tx_tip_frm    = load_ui_tex("cozy/tip_frame.png");
    tx_slot       = load_ui_tex("cozy/slot_frame.png");
    tx_hotbar_sel = load_ui_tex("cozy/hotbar_sel.png");
    tx_logo       = load_ui_tex("title_logo.png");
    ui_ready = 1;
}

void ui_core_shutdown(void)
{
    if (!ui_ready) return;
    Texture2D *all[] = { &tx_panel, &tx_btn, &tx_btn_hov, &tx_btn_dis, &tx_slider, &tx_slider_hov,
                         &tx_knob, &tx_knob_hov, &tx_field, &tx_field_hov, &tx_tip_bg, &tx_tip_frm,
                         &tx_slot, &tx_hotbar_sel, &tx_logo };
    for (int i = 0; i < 15; i++) if (all[i]->id > 0) { UnloadTexture(*all[i]); all[i]->id = 0; }
    ui_ready = 0;
}

static void draw_9slice(Texture2D tex, Rectangle r, int bl, int bt, int br, int bb, Color tint)
{
    if (tex.id == 0) {
        DrawRectangleRounded(r, 0.14f, 6, (Color){ 34, 38, 46, (unsigned char)(tint.a * 0.9f) });
        DrawRectangleRoundedLinesEx(r, 0.14f, 6, 1.5f, (Color){ 110, 128, 158, 190 });
        return;
    }
    int mbx = (int)(r.width * 0.42f), mby = (int)(r.height * 0.42f);
    if (mbx < 2) mbx = 2; if (mby < 2) mby = 2;
    if (bl > mbx) bl = mbx; if (br > mbx) br = mbx;
    if (bt > mby) bt = mby; if (bb > mby) bb = mby;
    NPatchInfo np = { { 0, 0, (float)tex.width, (float)tex.height }, bl, bt, br, bb, NPATCH_NINE_PATCH };
    DrawTextureNPatch(tex, np, r, (Vector2){ 0, 0 }, 0.0f, tint);
}

static Color cozy_rgb(float speed, float offset)
{
    return ColorFromHSV(fmodf((float)GetTime() * speed + offset, 360.0f), 0.38f, 1.0f);
}

float ui_s(float v) { return v * display_ui_scale(); }

int ui_fs(int base_1080_px)
{
    int sz = (int)(base_1080_px * display_ui_scale() + 0.5f);
    return sz < 13 ? 13 : sz;
}

void ui_pill(Rectangle r, Color tint)
{
    draw_9slice(tx_panel, r, 14, 14, 14, 14, tint);
}

void ui_slot(Rectangle r, int active, Color accent)
{
    // Pure CozyUI+ native rounded selection (NO harsh outer legacy rounded-rect wireframe!)
    draw_9slice(active ? tx_btn_hov : tx_btn, r, 14, 12, 14, 12,
                active ? (Color){ 168, 178, 246, 236 } : (Color){ 224, 224, 236, 152 });
    if (active) {
        DrawRectangleRounded((Rectangle){ r.x + ui_s(10.0f), r.y + r.height - ui_s(5.0f),
                                          r.width - ui_s(20.0f), ui_s(3.0f) }, 0.5f, 4, accent);
    }
}

void ui_panel(Rectangle r)
{
    draw_9slice(tx_panel, r, 22, 22, 22, 22, (Color){ 246, 244, 252, 242 });
}

void ui_panel_titled(Rectangle r, const char *title, Color accent)
{
    draw_9slice(tx_panel, r, 24, 24, 24, 24, (Color){ 248, 246, 254, 248 });
    float hh = ui_s(50.0f);
    Rectangle hdr = { r.x + ui_s(10.0f), r.y + ui_s(8.0f), r.width - ui_s(20.0f), hh };
    draw_9slice(tx_btn, hdr, 16, 12, 16, 12, (Color){ 224, 222, 238, 240 });
    Color glow = cozy_rgb(18.0f, 0.0f); glow.a = 135;
    DrawRectangleRounded((Rectangle){ hdr.x + ui_s(10.0f), hdr.y + ui_s(10.0f), ui_s(7.0f), hh - ui_s(20.0f) }, 0.5f, 4, accent);
    DrawRectangle((int)(hdr.x + ui_s(18.0f)), (int)(hdr.y + hh - 3), (int)(hdr.width - ui_s(36.0f)), 2, glow);
    int fsz = ui_fs(26);
    ui_text_shadow(title, (int)(hdr.x + ui_s(28.0f)), (int)(hdr.y + (hh - fsz) * 0.5f), fsz, (Color){ 252, 250, 246, 255 });
    (void)tx_tip_bg; (void)tx_tip_frm;
}

int ui_button(Rectangle r, const char *label, Color accent)
{
    Vector2 m = display_mouse();
    int hov = CheckCollisionPointRec(m, r);
    track_hover(r, hov);
    int down = hov && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    Rectangle dr = down ? (Rectangle){ r.x, r.y + 1.5f, r.width, r.height - 1.5f } : r;

    if (hov && tx_btn_hov.id > 0)
        draw_9slice(tx_btn_hov, dr, 18, 12, 18, 12, (Color){ 255, 255, 255, down ? 225 : 248 });
    else
        draw_9slice(tx_btn, dr, 18, 12, 18, 12, (Color){ 246, 244, 250, 244 });

    // CozyUI inner glowing edge capsule instead of sharp rectangular border
    float pw = ui_s(hov ? 8.0f : 5.5f);
    DrawRectangleRounded((Rectangle){ dr.x + ui_s(10.0f), dr.y + ui_s(12.0f), pw, dr.height - ui_s(24.0f) }, 0.5f, 4, accent);
    if (hov) DrawRectangleRounded((Rectangle){ dr.x + ui_s(20.0f), dr.y + dr.height - ui_s(5.0f), dr.width - ui_s(40.0f), ui_s(3.0f) }, 0.5f, 4, cozy_rgb(30.0f, 40.0f));

    int fsz = ui_fs(r.height > ui_s(56.0f) ? 25 : 22);
    int tw = ui_measure(label, fsz);
    int tx = (int)(dr.x + (dr.width - tw) * 0.5f);
    int ty = (int)(dr.y + (dr.height - fsz) * 0.5f);
    ui_text_shadow(label, tx, ty, fsz, hov ? (Color){ 255, 252, 224, 255 } : (Color){ 244, 242, 248, 255 });
    return hov && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

int ui_tab(Rectangle r, const char *label, int active)
{
    Vector2 m = display_mouse();
    int hov = CheckCollisionPointRec(m, r);
    track_hover(r, hov);
    if (active) draw_9slice(tx_btn_hov, r, 24, 18, 24, 18, (Color){ 255, 255, 255, 248 });
    else if (hov) draw_9slice(tx_slider_hov, r, 24, 18, 24, 18, (Color){ 238, 236, 250, 238 });
    else draw_9slice(tx_btn, r, 24, 18, 24, 18, (Color){ 214, 212, 222, 218 });

    if (active) {
        Color rg = cozy_rgb(24.0f, 30.0f);
        DrawRectangleRounded((Rectangle){ r.x + ui_s(14.0f), r.y + r.height - ui_s(6.0f), r.width - ui_s(28.0f), ui_s(3.5f) }, 0.5f, 4, rg);
    }
    int fsz = ui_fs(21);
    int tw = ui_measure(label, fsz);
    ui_text_shadow(label, (int)(r.x + (r.width - tw) * 0.5f), (int)(r.y + (r.height - fsz) * 0.5f),
                   fsz, active ? WHITE : (Color){ 214, 218, 228, 240 });
    int clk = hov && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
    if (clk) audio_play(SFX_UI_SWITCH, 0.50f);
    return clk;
}

int ui_slider(Rectangle r, const char *label, float *val, float lo, float hi, const char *fmt)
{
    Vector2 m = display_mouse();
    int hov = CheckCollisionPointRec(m, r);
    int changed = 0;
    if (hov && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        float t = (m.x - r.x) / (r.width > 1.0f ? r.width : 1.0f);
        if (t < 0.0f) t = 0.0f; if (t > 1.0f) t = 1.0f;
        *val = lo + t * (hi - lo); changed = 1;
    }
    float t = (hi > lo) ? (*val - lo) / (hi - lo) : 0.0f;
    if (t < 0.0f) t = 0.0f; if (t > 1.0f) t = 1.0f;

    draw_9slice(hov ? tx_slider_hov : tx_slider, r, 14, 10, 14, 10, WHITE);
    if (t > 0.01f) {
        Color fc = cozy_rgb(18.0f, 180.0f);
        fc.a = hov ? 168 : 132;
        float fh = r.height * 0.34f;
        if (fh < ui_s(10.0f)) fh = ui_s(10.0f);
        DrawRectangleRounded((Rectangle){ r.x + ui_s(8.0f), r.y + (r.height - fh) * 0.5f, (r.width - ui_s(16.0f)) * t, fh }, 0.45f, 4, fc);
    }
    float kw = ui_s(16.0f), kx = r.x + ui_s(5.0f) + t * (r.width - kw - ui_s(10.0f));
    Rectangle kr = { kx, r.y + ui_s(3.0f), kw, r.height - ui_s(6.0f) };
    draw_9slice(hov ? tx_knob_hov : tx_knob, kr, 6, 6, 6, 6, WHITE);

    char txt[96];
    snprintf(txt, sizeof txt, fmt, label, *val);
    int fsz = ui_fs(21);
    int tw = ui_measure(txt, fsz);
    ui_text_shadow(txt, (int)(r.x + (r.width - tw) * 0.5f), (int)(r.y + (r.height - fsz) * 0.5f), fsz, WHITE);
    return changed;
}

void ui_stat_bar(Rectangle r, const char *label, float ratio01, const char *val_txt, Color fill)
{
    if (ratio01 < 0.0f) ratio01 = 0.0f; if (ratio01 > 1.0f) ratio01 = 1.0f;
    int fsz = ui_fs(18);
    ui_text_shadow(label, (int)r.x, (int)r.y, fsz, (Color){ 214, 218, 228, 255 });
    ui_text_shadow(val_txt, (int)(r.x + r.width - ui_measure(val_txt, fsz)), (int)r.y, fsz, WHITE);

    Rectangle bar = { r.x, r.y + fsz + ui_s(5.0f), r.width, ui_s(12.0f) };
    draw_9slice(tx_slider, bar, 12, 4, 12, 4, (Color){ 228, 228, 236, 240 });
    if (ratio01 > 0.01f)
        DrawRectangleRounded((Rectangle){ bar.x + 2, bar.y + 2, (bar.width - 4) * ratio01, bar.height - 4 }, 0.4f, 4, fill);
}

static void append_utf8(char *buf, int cap, int cp)
{
    char tmp[8]; int n = 0;
    if (cp < 0x80) tmp[n++] = (char)cp;
    else if (cp < 0x800) { tmp[n++] = (char)(0xC0 | (cp >> 6)); tmp[n++] = (char)(0x80 | (cp & 0x3F)); }
    else if (cp < 0x10000) { tmp[n++] = (char)(0xE0 | (cp >> 12)); tmp[n++] = (char)(0x80 | ((cp >> 6) & 0x3F)); tmp[n++] = (char)(0x80 | (cp & 0x3F)); }
    else return;
    size_t len = strlen(buf);
    if ((int)len + n < cap) { memcpy(buf + len, tmp, (size_t)n); buf[len + n] = '\0'; }
}

void ui_text_field(Rectangle r, const char *label, char *buf, int cap, int field_id,
                   int *active_field, int digits_only)
{
    Vector2 m = display_mouse();
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, r)) *active_field = field_id;
    int focused = (*active_field == field_id);

    int lsz = ui_fs(19);
    ui_text_shadow(label, (int)r.x + 2, (int)(r.y - lsz - ui_s(6.0f)), lsz, (Color){ 224, 232, 248, 255 });
    draw_9slice(focused ? tx_field_hov : tx_field, r, 24, 18, 24, 18, WHITE);
    int fsz = ui_fs(22), blink = ((int)(GetTime() * 2.4) & 1);
    ui_text_shadow(focused && blink ? TextFormat("%s|", buf) : buf,
                   (int)(r.x + ui_s(16.0f)), (int)(r.y + (r.height - fsz) * 0.5f), fsz, WHITE);
    if (!focused) return;

    int ch = GetCharPressed();
    while (ch > 0) {
        if (digits_only ? (ch >= '0' && ch <= '9') : (ch >= 32)) append_utf8(buf, cap, ch);
        ch = GetCharPressed();
    }
    if (IsKeyPressed(KEY_BACKSPACE)) {
        size_t len = strlen(buf);
        while (len > 0 && ((unsigned char)buf[len - 1] & 0xC0) == 0x80) len--;
        if (len > 0) buf[len - 1] = '\0';
    }
}

void ui_brand_logo(int cx, int y, float t)
{
    float bob = sinf(t * 1.9f) * ui_s(3.5f);
    if (tx_logo.id > 0) {
        float lw = ui_s(900.0f), lh = lw * ((float)tx_logo.height / (float)tx_logo.width);
        Rectangle dst = { cx - lw * 0.5f, (float)y + bob, lw, lh };
        DrawTexturePro(tx_logo, (Rectangle){ 0, 0, (float)tx_logo.width, (float)tx_logo.height }, dst, (Vector2){ 0, 0 }, 0.0f, WHITE);
        const char *sub = "CozyUI+ 界面  ·  1024 精雕枪模  ·  开源方块战术射击";
        int ssz = ui_fs(19), sw = ui_measure(sub, ssz), px = (int)ui_s(22.0f), py = (int)(dst.y + lh + ui_s(6.0f));
        Rectangle badge = { (float)(cx - sw / 2 - px), (float)py, (float)(sw + px * 2), (float)(ssz + (int)ui_s(14.0f)) };
        draw_9slice(tx_panel, badge, 14, 12, 14, 12, (Color){ 238, 236, 248, 215 });
        DrawRectangleRounded((Rectangle){ badge.x + ui_s(16.0f), badge.y + badge.height - ui_s(4.0f), badge.width - ui_s(32.0f), ui_s(2.5f) }, 0.5f, 4, cozy_rgb(28.0f, 30.0f));
        ui_text_shadow(sub, cx - sw / 2, py + (int)ui_s(7.0f), ssz, (Color){ 255, 240, 204, 255 });
        Color vc = cozy_rgb(45.0f, 0.0f);
        ui_text_shadow("v6.0", (int)(dst.x + lw - ui_s(165.0f)), (int)(dst.y + ui_s(12.0f)), ui_fs(24), vc);
    } else {
        int sz = ui_fs(112), tw = ui_measure("OpenMCFPS", sz);
        ui_text_shadow("OpenMCFPS", cx - tw / 2, y, sz, WHITE);
    }
}
