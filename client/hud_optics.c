#include "hud_optics.h"

#include <math.h>
#include "raylib.h"
#include "rlgl.h"
#include "font_ui.h"
#include "ui_core.h"

// High-magnification optical sniper scope (4x / 8x mil-dot reticle)
void hud_draw_sniper_scope(int sw, int sh, int stage, float sway_x, float sway_y)
{
    rlDrawRenderBatchActive(); rlDisableDepthTest(); rlDisableDepthMask();

    // Lock scope bezel & reticle strictly to screen center so bullets always hit the exact red dot!
    (void)sway_x; (void)sway_y;
    int cx = sw / 2;
    int cy = sh / 2;
    float r = (float)(sh < sw ? sh : sw) * 0.44f;
    float outer = (float)(sw > sh ? sw : sh) + r;

    int top_h = (int)(cy - r) + 4;
    int bot_y = (int)(cy + r) - 4;
    int left_w = (int)(cx - r) + 4;
    int right_x = (int)(cx + r) - 4;
    if (top_h > 0) DrawRectangle(0, 0, sw, top_h, BLACK);
    if (bot_y < sh) DrawRectangle(0, bot_y, sw, sh - bot_y + 4, BLACK);
    if (left_w > 0) DrawRectangle(0, 0, left_w, sh, BLACK);
    if (right_x < sw) DrawRectangle(right_x, 0, sw - right_x + 4, sh, BLACK);
    DrawRing((Vector2){ (float)cx, (float)cy }, r - 2.0f, outer, 0, 360, 128, BLACK);

    DrawRing((Vector2){ (float)cx, (float)cy }, r - ui_s(24.0f), r, 0, 360, 80, (Color){ 6, 10, 14, 95 });
    DrawRing((Vector2){ (float)cx, (float)cy }, r - ui_s(4.0f), r + ui_s(3.0f), 0, 360, 80, (Color){ 32, 38, 46, 255 });

    Color hair = (Color){ 14, 18, 22, 240 };
    float htk = ui_s(1.4f);
    DrawLineEx((Vector2){ cx - r, (float)cy }, (Vector2){ cx + r, (float)cy }, htk, hair);
    DrawLineEx((Vector2){ (float)cx, cy - r }, (Vector2){ (float)cx, cy + r }, htk, hair);
    DrawLineEx((Vector2){ cx - r, (float)cy }, (Vector2){ cx - r * 0.34f, (float)cy }, ui_s(4.5f), BLACK);
    DrawLineEx((Vector2){ cx + r * 0.34f, (float)cy }, (Vector2){ cx + r, (float)cy }, ui_s(4.5f), BLACK);
    DrawLineEx((Vector2){ (float)cx, cy + r * 0.34f }, (Vector2){ (float)cx, cy + r }, ui_s(4.5f), BLACK);

    float step = r * 0.085f;
    for (int k = 1; k <= 5; k++) {
        float d = step * k;
        float w = (k % 2 == 0) ? ui_s(10.0f) : ui_s(6.0f);
        DrawLine(cx - (int)w, (int)(cy + d), cx + (int)w, (int)(cy + d), hair);
        DrawLine((int)(cx - d), cy - (int)ui_s(5.0f), (int)(cx - d), cy + (int)ui_s(5.0f), hair);
        DrawLine((int)(cx + d), cy - (int)ui_s(5.0f), (int)(cx + d), cy + (int)ui_s(5.0f), hair);
        if (k >= 2 && k <= 4) {
            DrawCircle((int)(cx - step * (k - 1)), (int)(cy + d), 1.8f, hair);
            DrawCircle((int)(cx + step * (k - 1)), (int)(cy + d), 1.8f, hair);
        }
    }
    DrawCircle(cx, cy, ui_s(4.0f), (Color){ 255, 48, 42, 110 });
    DrawCircle(cx, cy, ui_s(2.0f), (Color){ 255, 64, 58, 255 });

    int fsz = ui_fs(20);
    const char *mag = (stage == 2) ? "8.0x  MIL" : "4.0x  MIL";
    ui_text_shadow(mag, cx + (int)(r * 0.36f), cy + (int)(r * 0.14f), fsz, (Color){ 116, 248, 168, 235 });
}

void hud_draw_radar(const ClientWorld *w, int x, int y, int size)
{
    const Map *m = &w->map;
    if (m->w <= 0 || m->h <= 0) return;

    Rectangle bg = { (float)x, (float)y, (float)size, (float)size };
    DrawRectangleRounded(bg, 0.06f, 6, (Color){ 10, 15, 22, 212 });
    DrawRectangleRoundedLinesEx(bg, 0.06f, 6, 1.5f, (Color){ 88, 134, 178, 200 });

    float pad = 8.0f;
    float inner = (float)size - pad * 2.0f;
    float cell_px = inner / (float)(m->w > m->h ? m->w : m->h);
    float ox = (float)x + pad + (inner - m->w * cell_px) * 0.5f;
    float oy = (float)y + pad + (inner - m->h * cell_px) * 0.5f;

    for (int gz = 0; gz < m->h; gz++) {
        for (int gx = 0; gx < m->w; gx++) {
            MapCell c = m->cells[gz][gx];
            Color col;
            if (c.low_dm >= 40) continue;
            else if (c.ceil_top_dm > c.ceil_bot_dm && c.ceil_top_dm <= 35) col = (Color){ 112, 138, 164, 210 };
            else if (c.low_dm >= 10) col = (Color){ 136, 124, 102, 210 };
            else col = (Color){ 58, 70, 86, 210 };
            DrawRectangle((int)(ox + gx * cell_px), (int)(oy + gz * cell_px),
                          (int)ceilf(cell_px), (int)ceilf(cell_px), col);
        }
    }

    float inv_m = cell_px / MAP_CS(m);
    for (int si = 0; si < 2; si++) {
        if (!m->sites[si].valid) continue;
        int sx = (int)(ox + m->sites[si].x * inv_m);
        int sy = (int)(oy + m->sites[si].z * inv_m);
        Color sc = si == 0 ? (Color){ 255, 92, 82, 255 } : (Color){ 255, 206, 62, 255 };
        DrawCircleLines(sx, sy, m->sites[si].radius * inv_m, sc);
        ui_text_shadow(si == 0 ? "A" : "B", sx - 5, sy - 8, 15, sc);
    }

    if (w->game_mode == MODE_DEFUSE && (w->bomb_state == BOMB_DROPPED || w->bomb_state == BOMB_PLANTED)) {
        int bx = (int)(ox + w->bomb_x * inv_m);
        int by = (int)(oy + w->bomb_z * inv_m);
        float pulse = 4.0f + sinf((float)GetTime() * 8.0f) * 2.0f;
        Color bc = (w->bomb_state == BOMB_PLANTED) ? RED : GOLD;
        DrawCircle(bx, by, 4.0f, bc);
        DrawCircleLines(bx, by, pulse + 3.0f, bc);
    }

    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (i == w->my_id || !w->players[i].active || !w->players[i].alive) continue;
        if (w->game_mode == MODE_FFA || w->players[i].team != w->my_team) continue;
        int px = (int)(ox + w->players[i].x * inv_m);
        int py = (int)(oy + w->players[i].z * inv_m);
        Color tc = (w->players[i].team == TEAM_T) ? (Color){ 255, 148, 86, 255 } : (Color){ 88, 198, 255, 255 };
        DrawCircle(px, py, 3.6f, tc);
    }

    int lx = (int)(ox + w->local.x * inv_m);
    int ly = (int)(oy + w->local.z * inv_m);
    float fx = sinf(w->cam_yaw), fz = cosf(w->cam_yaw);
    DrawLineEx((Vector2){ (float)lx, (float)ly }, (Vector2){ lx + fx * 12.0f, ly + fz * 12.0f }, 2.2f, WHITE);
    DrawCircle(lx, ly, 4.5f, (Color){ 86, 255, 152, 255 });
    DrawCircleLines(lx, ly, 5.0f, BLACK);
}
