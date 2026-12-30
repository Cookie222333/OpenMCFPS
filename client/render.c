#include "render.h"

#include <math.h>
#include "raylib.h"
#include "rlgl.h"
#include "avatar.h"
#include "display.h"
#include "font_ui.h"
#include "gun_models.h"
#include "map_mesh.h"
#include "mc_model.h"
#include "mc_skin.h"
#include "nade_models.h"
#include "physics.h"
#include "raycast.h"
#include "shader_world.h"
#include "spectator.h"
#include "textures.h"
#include "voxel_map.h"
#include "weapons.h"

static int r_ready = 0;

void render_init(void)
{
    if (r_ready) return;
    shader_world_init();
    textures_init(3);
    gun_models_init();
    mc_skin_init();
    avatar_init();
    r_ready = 1;
}

void render_shutdown(void)
{
    if (!r_ready) return;
    map_mesh_shutdown();
    gun_models_shutdown();
    avatar_shutdown();
    mc_skin_shutdown();
    textures_shutdown();
    shader_world_shutdown();
    r_ready = 0;
}

static void draw_bomb_world(const ClientWorld *w, float t)
{
    if (w->game_mode != MODE_DEFUSE) return;
    if (w->bomb_state != BOMB_DROPPED && w->bomb_state != BOMB_PLANTED) return;
    Vector3 bp = { w->bomb_x, w->bomb_y + 0.16f, w->bomb_z };
    DrawCube(bp, 0.44f, 0.34f, 0.36f, (Color){ 198, 46, 42, 255 });
    DrawCube(bp, 0.46f, 0.11f, 0.38f, (Color){ 242, 242, 242, 255 });
    DrawCube((Vector3){ bp.x, bp.y + 0.19f, bp.z }, 0.24f, 0.06f, 0.20f, (Color){ 42, 48, 56, 255 });
    int blink = (w->bomb_state == BOMB_PLANTED) ? (((int)(t * (w->bomb_timer < 10.0f ? 10.0f : 3.2f))) & 1) : (((int)(t * 2.0f)) & 1);
    DrawCube((Vector3){ bp.x, bp.y + 0.25f, bp.z }, 0.11f, 0.08f, 0.11f, blink ? (Color){ 255, 48, 42, 255 } : (Color){ 72, 16, 16, 255 });
    if (w->bomb_state == BOMB_DROPPED)
        DrawCircle3D((Vector3){ bp.x, w->bomb_y + 0.04f, bp.z }, 0.65f + sinf(t * 4.0f) * 0.10f, (Vector3){ 1, 0, 0 }, 90.0f, GOLD);
}

// Volumetric layered smoke cloud (dense billowing puffs!) & animated Molotov blazing fire pool!
float render_draw_nades(const ClientWorld *w, Vector3 cam_pos, float t)
{
    float in_smoke = 0.0f;
    for (int i = 0; i < MAX_NADES; i++) {
        const ViewNade *nd = &w->nades[i];
        if (!nd->active) continue;
        Vector3 np = { nd->x, nd->y, nd->z };
        if (nd->state == NSTATE_SMOKE) {
            // Layered soft volumetric smoke: dense opaque core + billowing feathered outer vapor puffs!
            for (int k = 0; k < 10; k++) {
                float ang = (float)k * 0.63f + t * 0.16f * ((k & 1) ? 1.0f : -1.0f);
                float rad = (k < 4) ? 0.55f : 1.55f + sinf(t * 0.7f + k) * 0.22f;
                float py = np.y + 0.85f + (float)(k % 4) * 0.52f;
                unsigned char tn = (unsigned char)(156 + (k % 3) * 14);
                DrawSphere((Vector3){ np.x + cosf(ang) * rad, py, np.z + sinf(ang) * rad },
                           1.95f - (k % 3) * 0.15f, (Color){ tn, (unsigned char)(tn + 4), (unsigned char)(tn + 8), 242 });
            }
            for (int k = 0; k < 18; k++) {
                float ang = (float)k * 1.15f - t * 0.24f * ((k & 1) ? 1.0f : -1.0f);
                float rad = 2.0f + (float)(k % 3) * 0.62f + sinf(t * 1.1f + k) * 0.20f;
                float py = np.y + 0.75f + (float)(k % 5) * 0.60f + sinf(t * 1.5f + k * 0.6f) * 0.12f;
                float sz = 1.25f + (float)(k % 3) * 0.28f;
                unsigned char tn = (unsigned char)(194 + (k % 4) * 12);
                DrawSphere((Vector3){ np.x + cosf(ang) * rad, py, np.z + sinf(ang) * rad },
                           sz, (Color){ tn, (unsigned char)(tn + 4), (unsigned char)(tn + 9), 112 });
            }
            float dx = cam_pos.x - np.x, dy = cam_pos.y - (np.y + 1.5f), dz = cam_pos.z - np.z;
            float dist = sqrtf(dx * dx + dy * dy + dz * dz);
            if (dist < 4.5f) {
                float cov = 1.0f - (dist - 1.6f) / 2.9f;
                if (cov > 1.0f) cov = 1.0f;
                if (cov > in_smoke) in_smoke = cov;
            }
        } else if (nd->state == NSTATE_FIRE) {
            // Blazing Molotov fire pool: scorched crater + glowing lava center + tapered cone flames + embers!
            DrawCylinder((Vector3){ np.x, np.y - 0.04f, np.z }, 3.45f, 3.65f, 0.06f, 20, (Color){ 48, 18, 10, 215 });
            DrawCylinder((Vector3){ np.x, np.y - 0.02f, np.z }, 2.15f, 2.35f, 0.05f, 16, (Color){ 196, 62, 16, 175 });
            for (int k = 0; k < 24; k++) {
                float ang = (float)k * 0.84f + sinf(t * 2.5f + k) * 0.16f;
                float rad = (k < 6) ? 0.55f + (k % 2) * 0.45f : 1.75f + sinf(k * 2.3f) * 0.95f;
                float fh = 0.58f + fabsf(sinf(t * 10.0f + k * 1.6f)) * 1.15f;
                float br = (k % 3 == 0) ? 0.24f : (k % 3 == 1 ? 0.34f : 0.42f);
                Color fc = (k % 3 == 0) ? (Color){ 255, 240, 118, 225 }
                         : (k % 3 == 1) ? (Color){ 255, 134, 24, 195 } : (Color){ 214, 42, 14, 175 };
                DrawCylinder((Vector3){ np.x + cosf(ang) * rad, np.y, np.z + sinf(ang) * rad },
                             0.02f, br, fh, 6, fc);
            }
            for (int e = 0; e < 10; e++) {
                float phase = fmodf(t * 1.8f + e * 0.31f, 1.0f);
                float ea = e * 1.9f + t * 0.8f;
                DrawCube((Vector3){ np.x + cosf(ea) * 1.8f, np.y + 0.4f + phase * 2.2f, np.z + sinf(ea) * 1.8f },
                         0.08f, 0.08f, 0.08f, (Color){ 255, 212, 74, (unsigned char)((1.0f - phase) * 240.0f) });
            }
        } else {
            nade_draw_world(nd->type, np, 1.0f, t);
        }
    }
    return in_smoke;
}

static void draw_site_waypoints(const ClientWorld *w, Camera3D cam, Vector3 fwd)
{
    if (w->game_mode != MODE_DEFUSE) return;
    for (int si = 0; si < 2; si++) {
        if (!w->map.sites[si].valid) continue;
        Vector3 sp = { w->map.sites[si].x, w->map.sites[si].y + 2.4f, w->map.sites[si].z };
        float dx = sp.x - w->cam_x, dz = sp.z - w->cam_z;
        if (dx * fwd.x + dz * fwd.z <= 0.6f) continue;
        Vector2 p2 = GetWorldToScreen(sp, cam);
        int planted = (w->bomb_state == BOMB_PLANTED && w->bomb_site == si);
        Color col = planted ? RED : (si == 0 ? (Color){ 255, 118, 96, 235 } : (Color){ 255, 206, 76, 235 });
        const char *tag = TextFormat("[%c] %.0fm", si == 0 ? 'A' : 'B', sqrtf(dx * dx + dz * dz));
        int tw = ui_measure(tag, 16);
        DrawRectangle((int)p2.x - tw / 2 - 6, (int)p2.y - 11, tw + 12, 22, (Color){ 10, 14, 22, 170 });
        DrawRectangleLines((int)p2.x - tw / 2 - 6, (int)p2.y - 11, tw + 12, 22, col);
        ui_text_shadow(tag, (int)p2.x - tw / 2, (int)p2.y - 8, 16, col);
    }
}

static float draw_scene_3d(const ClientWorld *w, const ClientConfig *cfg, Camera3D cam, Vector3 cam_pos, float time_sec, int hide_pid)
{
    shader_world_set_shadow_cfg(cfg->shadow_strength, cfg->shadow_size);
    if (shader_shadow_begin(w->map.theme, cfg->sky_style, cam_pos, cfg->quality)) {
        voxel_map_draw_shadow();
        for (int i = 0; i < MAX_PLAYERS; i++) {
            if (!w->players[i].active || !w->players[i].alive) continue;
            const ViewPlayer *p = &w->players[i];
            DrawCube((Vector3){ p->x, p->y + 0.9f, p->z }, 0.56f, 1.80f, 0.42f, WHITE);
        }
        shader_shadow_end();
    }
    shader_world_update(w->map.theme, cfg->sky_style, cfg->quality, cam_pos);
    ClearBackground(theme_sky_color(w->map.theme));
    BeginMode3D(cam);
    shader_world_draw_sky(w->map.theme, cfg->sky_style, cam_pos);
    map_mesh_draw(&w->map, cfg->quality, time_sec);
    draw_bomb_world(w, time_sec);

    for (int i = 0; i < MAX_PLAYERS; i++) {
        if ((i == w->my_id && !w->spec_active) || i == hide_pid || !w->players[i].active || !w->players[i].alive) continue;
        const ViewPlayer *p = &w->players[i];
        McAnim ma = { p->walk_phase, p->speed01, p->pitch, time_sec + (float)i, p->reload_anim,
                      p->strafe_lean, p->land_squish, p->crouched, !p->on_ground, p->weapon,
                      (w->game_mode == MODE_FFA ? -1 : p->team), p->hurt, 1, 1, p->has_bomb, 0.0f };
        mc_draw_player(mc_skin_get(p->name), (Vector3){ p->x, p->y, p->z }, p->yaw, &ma);
    }

    float in_smoke = render_draw_nades(w, cam_pos, time_sec);
    for (int i = 0; i < MAX_DECALS; i++) if (w->decals[i].ttl > 0.0f) {
        float s = w->decals[i].size; DrawCube((Vector3){ w->decals[i].x, w->decals[i].y, w->decals[i].z }, s, s, s, (Color){ 28, 26, 24, 235 });
    }
    for (int i = 0; i < MAX_PARTICLES; i++) if (w->parts[i].ttl > 0.0f) {
        const FxParticle *pt = &w->parts[i];
        DrawCube((Vector3){ pt->x, pt->y, pt->z }, pt->size, pt->size, pt->size, (Color){ pt->r, pt->g, pt->b, 255 });
    }
    shader_world_draw_weather(w->map.theme, cfg->sky_style, cam_pos);
    EndMode3D();
    return in_smoke;
}

void render_world(const ClientWorld *w, const ClientConfig *cfg, float time_sec)
{
    float tilt_rad = cfg->strafe_tilt_deg * 0.01745329f;
    float fp = 0.0f, fy = 0.0f, froll = -w->strafe_roll * tilt_rad;
    if (w->flinch_t > 0.0f) {
        float env = w->flinch_t / (w->flinch_hs ? 0.34f : 0.18f);
        float osc = sinf(w->flinch_t * (w->flinch_hs ? 56.0f : 42.0f));
        fp = w->flinch_amp * env * (0.65f + 0.35f * osc);
        fy = w->flinch_amp * env * osc * 0.45f;
        froll += w->flinch_amp * env * (w->flinch_hs ? 2.4f : 1.1f) * osc;
    }

    float pitch = w->cam_pitch + fp; if (pitch > 1.48f) pitch = 1.48f; if (pitch < -1.48f) pitch = -1.48f;
    float yaw = w->cam_yaw + fy, cp = cosf(pitch);
    Vector3 fwd = { sinf(yaw) * cp, sinf(pitch), cosf(yaw) * cp };
    Vector3 right = { -cosf(yaw), 0.0f, sinf(yaw) };
    Vector3 up = { right.x * sinf(froll), cosf(froll), right.z * sinf(froll) };

    const WeaponDef *wd = weapon_def(w->local.weapon);
    float fov = cfg->fov;
    if (wd->optic == OPTIC_SNIPER && w->scope_stage > 0 && !w->reloading) fov = (w->scope_stage == 2) ? 11.0f : wd->ads_fov;
    else if (wd->optic == OPTIC_REFLEX && w->ads_blend > 0.001f) fov = cfg->fov + (wd->ads_fov - cfg->fov) * w->ads_blend;

    Vector3 cam_pos = { w->cam_x, w->cam_y - w->land_drop * 0.12f, w->cam_z };
    Camera3D cam = { cam_pos, { cam_pos.x + fwd.x, cam_pos.y + fwd.y, cam_pos.z + fwd.z }, up, fov, CAMERA_PERSPECTIVE };
    int hide_pid = -1;
    if (spectator_get_camera(w, cfg->fov, &cam, &fwd, &hide_pid)) cam_pos = cam.position;

    float in_smoke = draw_scene_3d(w, cfg, cam, cam_pos, time_sec, hide_pid);

    // Keep all 2D overlays (smoke mist / waypoints / teammate names) out of the depth buffer!
    rlDrawRenderBatchActive();
    rlDisableDepthTest();
    rlDisableDepthMask();
    // Underwater crystal cyan-blue refraction tint when camera eyes are submerged!
    if (phys_water_at(w->map.vcol, cam_pos.x, cam_pos.y, cam_pos.z)) {
        int sw = display_w(), sh = display_h();
        DrawRectangle(0, 0, sw, sh, (Color){ 18, 108, 152, 118 });
        DrawRectangleGradientV(0, 0, sw, sh / 3, (Color){ 90, 210, 245, 42 }, (Color){ 12, 68, 106, 0 });
    }
    // Dense full-screen gray mist overlay when standing inside a smoke cloud!
    if (in_smoke > 0.01f)
        DrawRectangle(0, 0, display_w(), display_h(), (Color){ 204, 212, 218, (unsigned char)(in_smoke * 244.0f) });

    draw_site_waypoints(w, cam, fwd);

    // STRICT ANTI-WALLHACK NAMEPLATE POLICY:
    // - FFA: NEVER show anyone's name!
    // - Defusal / TDM: NEVER show enemy names! Show teammates ONLY with unobstructed LOS!
    if (w->online && w->game_mode != MODE_FFA) {
        for (int i = 0; i < MAX_PLAYERS; i++) {
            if (i == w->my_id || !w->players[i].active || !w->players[i].alive) continue;
            const ViewPlayer *p = &w->players[i];
            if (p->team != w->my_team) continue;
            float dx = p->x - cam_pos.x, dy = (p->y + 1.55f) - cam_pos.y, dz = p->z - cam_pos.z;
            if (dx * fwd.x + dz * fwd.z <= 0.5f) continue;
            float dist = sqrtf(dx * dx + dy * dy + dz * dz);
            if (dist < 0.2f || raycast_map(&w->map, cam_pos.x, cam_pos.y, cam_pos.z, dx / dist, dy / dist, dz / dist, dist) < dist - 0.5f) continue;
            Vector2 sp = GetWorldToScreen((Vector3){ p->x, p->y + (p->crouched ? 1.72f : 2.12f), p->z }, cam);
            Color nc = (p->team == TEAM_T) ? (Color){ 255, 198, 128, 235 } : (Color){ 116, 214, 255, 235 };
            ui_text_shadow(p->name, (int)sp.x - ui_measure(p->name, 14) / 2, (int)sp.y - 8, 14, nc);
        }
    }
    rlDrawRenderBatchActive();
    rlEnableDepthTest();
    rlEnableDepthMask();

    if (w->spec_active) {
        if (hide_pid >= 0 && hide_pid < MAX_PLAYERS && w->players[hide_pid].alive) {
            const ViewPlayer *sp = &w->players[hide_pid];
            GunAnimState ga = { 0 }; ga.walk_bob = sp->walk_phase; ga.reload_t = sp->reload_anim; ga.optic_color = cfg->optic_color;
            gun_draw_viewmodel(sp->weapon, &ga, mc_skin_get(sp->name));
        }
    } else if (w->local.alive && w->held_nade >= 0 && w->held_nade < 4) {
        nade_draw_viewmodel(w->held_nade, w->walk_bob, w->equip_t, w->inspect_t,
                            w->strafe_roll * (cfg->strafe_tilt_deg / 3.0f), mc_skin_get(cfg->name), time_sec);
    } else if (w->local.alive && !(wd->optic == OPTIC_SNIPER && w->scope_stage > 0 && !w->reloading)) {
        GunAnimState ga = {
            w->recoil, w->recoil_x, w->recoil_y, w->sway_x, w->sway_y,
            w->reload_t, w->bolt_t, w->equip_t, w->swing_t, w->swing_heavy,
            w->inspect_t, w->ads_blend, (w->local.weapon == WEAP_C4 ? (float)w->action_prog / 255.0f : 0.0f),
            w->walk_bob, w->strafe_roll * (cfg->strafe_tilt_deg / 3.0f), w->land_drop, w->muzzle_t > 0.0f, cfg->optic_color
        };
        gun_draw_viewmodel(w->local.weapon, &ga, mc_skin_get(cfg->name));
    }
}
