#include "spectator.h"

#include <math.h>
#include <stdio.h>
#include "audio.h"
#include "avatar.h"
#include "display.h"
#include "font_ui.h"
#include "lang.h"
#include "raycast.h"
#include "ui_core.h"
#include "weapons.h"

static int valid_target(const ClientWorld *w, int idx, int prefer_team)
{
    if (idx < 0 || idx >= MAX_PLAYERS || idx == w->my_id) return 0;
    const ViewPlayer *p = &w->players[idx];
    if (!p->active || !p->alive) return 0;
    if (prefer_team && w->game_mode != MODE_FFA && p->team != w->my_team) return 0;
    return 1;
}

static int find_next_target(const ClientWorld *w, int cur, int dir)
{
    // First pass: prefer living teammates; second pass: any living player/bot
    for (int pass = 0; pass < 2; pass++) {
        int pref = (pass == 0);
        for (int step = 1; step <= MAX_PLAYERS; step++) {
            int idx = (cur + dir * step + MAX_PLAYERS * 4) % MAX_PLAYERS;
            if (valid_target(w, idx, pref)) return idx;
        }
    }
    return -1;
}

void spectator_toggle_manual(ClientWorld *w)
{
    if (!w) return;
    w->spec_manual = !w->spec_manual;
    if (w->spec_manual) {
        w->spec_active = 1;
        w->spec_mode = SPEC_THIRD_PERSON;
        w->spec_x = w->cam_x; w->spec_y = w->cam_y + 1.5f; w->spec_z = w->cam_z;
        w->spec_yaw = w->cam_yaw; w->spec_pitch = w->cam_pitch;
        w->spec_target = find_next_target(w, w->my_id >= 0 ? w->my_id : 0, 1);
        if (w->spec_target < 0) w->spec_mode = SPEC_FREE_ROAM;
    } else if (w->local.alive) {
        w->spec_active = 0;
    }
    audio_play(SFX_UI_SWITCH, 0.5f);
}

void spectator_update(ClientWorld *w, float dt, float mdx, float mdy, float sens)
{
    if (!w) return;
    int want = (!w->local.alive || w->spec_manual);
    if (!want) { w->spec_active = 0; return; }

    if (!w->spec_active) {
        w->spec_active = 1;
        w->spec_mode = SPEC_FIRST_PERSON;
        w->spec_x = w->cam_x; w->spec_y = w->cam_y + 1.5f; w->spec_z = w->cam_z;
        w->spec_yaw = w->cam_yaw; w->spec_pitch = w->cam_pitch;
        w->spec_target = find_next_target(w, w->my_id >= 0 ? w->my_id : 0, 1);
        if (w->spec_target < 0) w->spec_mode = SPEC_FREE_ROAM;
    }

    if (w->spec_mode != SPEC_FREE_ROAM && !valid_target(w, w->spec_target, 0)) {
        w->spec_target = find_next_target(w, w->spec_target >= 0 ? w->spec_target : 0, 1);
        if (w->spec_target < 0) w->spec_mode = SPEC_FREE_ROAM;
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        int nxt = find_next_target(w, w->spec_target >= 0 ? w->spec_target : 0, 1);
        if (nxt >= 0) {
            w->spec_target = nxt;
            if (w->spec_mode == SPEC_FREE_ROAM) w->spec_mode = SPEC_FIRST_PERSON;
            audio_play(SFX_CLICK, 0.4f);
        }
    } else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
        int prv = find_next_target(w, w->spec_target >= 0 ? w->spec_target : 0, -1);
        if (prv >= 0) {
            w->spec_target = prv;
            if (w->spec_mode == SPEC_FREE_ROAM) w->spec_mode = SPEC_FIRST_PERSON;
            audio_play(SFX_CLICK, 0.4f);
        }
    }
    if (IsKeyPressed(KEY_SPACE)) {
        w->spec_mode = (w->spec_mode + 1) % 3;
        if (w->spec_mode != SPEC_FREE_ROAM && !valid_target(w, w->spec_target, 0))
            w->spec_target = find_next_target(w, 0, 1);
        if (w->spec_mode != SPEC_FREE_ROAM && w->spec_target < 0) w->spec_mode = SPEC_FREE_ROAM;
        if (w->spec_mode == SPEC_FREE_ROAM && w->spec_target >= 0 && valid_target(w, w->spec_target, 0)) {
            const ViewPlayer *p = &w->players[w->spec_target];
            w->spec_x = p->x; w->spec_y = p->y + 2.4f; w->spec_z = p->z;
            w->spec_yaw = p->yaw; w->spec_pitch = -0.15f;
        }
        audio_play(SFX_UI_SWITCH, 0.45f);
    }

    // Orbit or free-roam mouse look
    w->spec_yaw -= mdx * sens;
    w->spec_pitch -= mdy * sens;
    if (w->spec_pitch > 1.48f) w->spec_pitch = 1.48f;
    if (w->spec_pitch < -1.48f) w->spec_pitch = -1.48f;

    if (w->spec_mode == SPEC_FREE_ROAM) {
        float spd = (IsKeyDown(KEY_LEFT_SHIFT) ? 24.0f : 11.0f) * dt;
        float cp = cosf(w->spec_pitch);
        float fx = sinf(w->spec_yaw) * cp, fy = sinf(w->spec_pitch), fz = cosf(w->spec_yaw) * cp;
        float rx = -cosf(w->spec_yaw), rz = sinf(w->spec_yaw);
        if (IsKeyDown(KEY_W)) { w->spec_x += fx * spd; w->spec_y += fy * spd; w->spec_z += fz * spd; }
        if (IsKeyDown(KEY_S)) { w->spec_x -= fx * spd; w->spec_y -= fy * spd; w->spec_z -= fz * spd; }
        if (IsKeyDown(KEY_D)) { w->spec_x += rx * spd; w->spec_z += rz * spd; }
        if (IsKeyDown(KEY_A)) { w->spec_x -= rx * spd; w->spec_z -= rz * spd; }
        if (IsKeyDown(KEY_E)) w->spec_y += spd;
        if (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_Q)) w->spec_y -= spd;
    }
}

int spectator_get_camera(const ClientWorld *w, float base_fov, Camera3D *out_cam, Vector3 *out_fwd, int *out_hide_pid)
{
    if (!w || !w->spec_active) return 0;
    *out_hide_pid = -1;
    if (w->spec_mode == SPEC_FIRST_PERSON && valid_target(w, w->spec_target, 0)) {
        const ViewPlayer *p = &w->players[w->spec_target];
        float cp = cosf(p->pitch);
        Vector3 fwd = { sinf(p->yaw) * cp, sinf(p->pitch), cosf(p->yaw) * cp };
        Vector3 pos = { p->x, p->y + (p->crouched ? 1.18f : 1.56f), p->z };
        *out_cam = (Camera3D){ pos, { pos.x + fwd.x, pos.y + fwd.y, pos.z + fwd.z }, { 0, 1, 0 }, base_fov, CAMERA_PERSPECTIVE };
        *out_fwd = fwd;
        *out_hide_pid = w->spec_target;
        return 1;
    }
    if (w->spec_mode == SPEC_THIRD_PERSON && valid_target(w, w->spec_target, 0)) {
        const ViewPlayer *p = &w->players[w->spec_target];
        Vector3 pivot = { p->x, p->y + 1.55f, p->z };
        float cp = cosf(w->spec_pitch);
        Vector3 fwd = { sinf(w->spec_yaw) * cp, sinf(w->spec_pitch), cosf(w->spec_yaw) * cp };
        float dist = 3.8f;
        float hit = raycast_map(&w->map, pivot.x, pivot.y, pivot.z, -fwd.x, -fwd.y, -fwd.z, dist);
        if (hit < dist) dist = hit > 0.55f ? hit - 0.35f : 0.35f;
        Vector3 pos = { pivot.x - fwd.x * dist, pivot.y - fwd.y * dist + 0.25f, pivot.z - fwd.z * dist };
        *out_cam = (Camera3D){ pos, pivot, { 0, 1, 0 }, base_fov, CAMERA_PERSPECTIVE };
        *out_fwd = fwd;
        return 1;
    }
    float cp = cosf(w->spec_pitch);
    Vector3 fwd = { sinf(w->spec_yaw) * cp, sinf(w->spec_pitch), cosf(w->spec_yaw) * cp };
    Vector3 pos = { w->spec_x, w->spec_y, w->spec_z };
    *out_cam = (Camera3D){ pos, { pos.x + fwd.x, pos.y + fwd.y, pos.z + fwd.z }, { 0, 1, 0 }, base_fov, CAMERA_PERSPECTIVE };
    *out_fwd = fwd;
    return 1;
}

void spectator_draw_hud(const ClientWorld *w, const ClientConfig *cfg)
{
    if (!w || !w->spec_active) return;
    int sw = display_w(), sh = display_h(), cx = sw / 2;
    static const char *MODES[3] = { "第一人称观战", "第三人称观战", "自由漫游视角" };
    int has_t = (w->spec_mode != SPEC_FREE_ROAM && valid_target(w, w->spec_target, 0));

    float pw = ui_s(520.0f), ph = ui_s(has_t ? 92.0f : 62.0f);
    Rectangle box = { cx - pw * 0.5f, sh - ph - ui_s(24.0f), pw, ph };
    ui_panel(box);

    if (has_t) {
        const ViewPlayer *p = &w->players[w->spec_target];
        Color tc = (p->team == TEAM_T) ? (Color){ 242, 112, 92, 255 } : (Color){ 96, 186, 255, 255 };
        Rectangle av = { box.x + ui_s(14.0f), box.y + ui_s(14.0f), ui_s(62.0f), ui_s(62.0f) };
        avatar_draw(p->name, 0, cfg->avatar_style, av, 0);
        ui_text_shadow(TextFormat("%s  [%s]", p->name, p->team == TEAM_T ? "T" : "CT"),
                       (int)(av.x + av.width + ui_s(14.0f)), (int)(box.y + ui_s(12.0f)), ui_fs(22), tc);
        ui_text_shadow(TextFormat("HP %d  ·  %s  ·  K/D %d/%d", p->hp, lang_weapon_name(p->weapon), p->kills, p->deaths),
                       (int)(av.x + av.width + ui_s(14.0f)), (int)(box.y + ui_s(42.0f)), ui_fs(17), WHITE);
        const char *mtag = MODES[w->spec_mode % 3];
        ui_text_shadow(mtag, (int)(box.x + box.width - ui_measure(mtag, ui_fs(15)) - ui_s(16.0f)),
                       (int)(box.y + ui_s(14.0f)), ui_fs(15), GOLD);
    } else {
        const char *hdr = "自由漫游观战  (WASD 飞行 · E 上升 · Ctrl 下降 · Shift 加速)";
        ui_text_shadow(hdr, cx - ui_measure(hdr, ui_fs(17)) / 2, (int)(box.y + ui_s(12.0f)), ui_fs(17), GOLD);
    }
    const char *hint = "[左/右键] 切换观战选手  ·  [Space] 切换视角  ·  [M] 切换观战模式";
    ui_text_shadow(hint, cx - ui_measure(hint, ui_fs(14)) / 2, (int)(box.y + box.height - ui_s(24.0f)), ui_fs(14), (Color){ 194, 212, 232, 235 });
}
