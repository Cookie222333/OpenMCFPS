#include "viewer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "raylib.h"
#include "config.h"
#include "font_ui.h"
#include "gc_offline.h"
#include "gun_models.h"
#include "hud.h"
#include "hud_optics.h"
#include "lang.h"
#include "map.h"
#include "map_mesh.h"
#include "mc_model.h"
#include "mc_skin.h"
#include "menu.h"
#include "panorama.h"
#include "render.h"
#include "shader_world.h"
#include "textures.h"
#include "ui_core.h"
#include "voxel_map.h"
#include "weapons.h"

static void setup_scene_cam(const Map *m, Camera3D *cam)
{
    if (m->index == 0)
        *cam = (Camera3D){ { 57.0f, 3.0f, 66.0f }, { 57.0f, 2.2f, 40.0f }, { 0, 1, 0 }, 78.0f, CAMERA_PERSPECTIVE };
    else
        *cam = (Camera3D){ { 40.0f, 2.6f, 40.0f }, { 40.0f, 1.8f, 18.0f }, { 0, 1, 0 }, 78.0f, CAMERA_PERSPECTIVE };
}

int viewer_run(const char *kind, const char *arg, const char *out_png)
{
    const int W = 1600, H = 900;
    SetConfigFlags(FLAG_WINDOW_HIDDEN | FLAG_MSAA_4X_HINT);
    InitWindow(W, H, "OpenMCFPS Viewer");
    font_ui_init(); ui_core_init(); render_init(); panorama_init(); lang_set(LANG_ZH);

    ClientConfig cfg; config_defaults(&cfg);
    textures_set_quality(cfg.quality); gun_models_set_quality(cfg.quality);
    snprintf(cfg.name, NAME_LEN, "%s", (!strcmp(kind, "skin") && arg[0]) ? arg : "Notch");
    mc_skin_request_blocking(cfg.name);

    if (!strcmp(kind, "mb")) {
        ClientWorld hw = { 0 }; hw.held_nade = -1;
        map_load(&hw.map, 0); map_mesh_build(&hw.map);
        hw.online = 1; hw.my_id = 0; hw.game_mode = MODE_DEFUSE; hw.server_tick_rate = 30;
        hw.local.alive = 1; hw.local.hp = 100; hw.local.weapon = WEAP_AK47;
        hw.local.primary_weap = WEAP_AK47; hw.local.secondary_weap = WEAP_GLOCK;
        hw.local.ammo[WEAP_AK47] = 30; hw.local.reserve[WEAP_AK47] = 90;
        hw.cam_x = 57.0f; hw.cam_y = 3.0f; hw.cam_z = 66.0f; hw.cam_yaw = 3.14159f; hw.cam_pitch = -0.03f;
        hw.players[0].active = 1; hw.players[0].alive = 1; hw.players[0].team = TEAM_T;
        hw.players[1].active = 1; hw.players[1].alive = 1; hw.players[1].team = TEAM_CT;
        hw.players[1].x = 57.0f; hw.players[1].y = 0.2f; hw.players[1].z = 54.0f; hw.players[1].weapon = WEAP_AK47;
        snprintf(hw.players[1].name, NAME_LEN, "Alex");
        // Direct render verification without motion blur
        for (int f = 0; f < 2; f++) {
            BeginDrawing();
            render_world(&hw, &cfg, 1.0f + f * 0.03f);
            hud_draw(&hw, &cfg, 0, 0);
            EndDrawing();
        }
        Image img = LoadImageFromScreen();
        ExportImage(img, out_png); UnloadImage(img);
        map_mesh_shutdown();
        panorama_shutdown(); render_shutdown(); ui_core_shutdown(); font_ui_shutdown();
        CloseWindow();
        return 0;
    }

    RenderTexture2D rt = LoadRenderTexture(W, H);
    BeginTextureMode(rt);
    ClearBackground((Color){ 18, 26, 38, 255 });

    if (!strcmp(kind, "menu") || !strcmp(kind, "buy") || !strcmp(kind, "host") || !strcmp(kind, "settings")) {
        ClientWorld fake = { 0 }; fake.held_nade = -1;
        fake.online = 1; fake.game_mode = MODE_DEFUSE; fake.buy_time = 16.0f; fake.in_buy_zone = 1;
        fake.money = 4750; fake.armor = 100; fake.helmet = 1;
        fake.nades_inv[0] = 1; fake.nades_inv[1] = 1; fake.nades_inv[2] = 1; fake.nades_inv[3] = 1;
        fake.local.primary_weap = WEAP_AK47; fake.local.secondary_weap = WEAP_GLOCK;
        UiScreen scr = !strcmp(kind, "buy") ? SCR_BUY :
                       (!strcmp(kind, "host") ? SCR_HOST : (!strcmp(kind, "settings") ? SCR_SETTINGS : SCR_MAIN));
        menu_update_draw(&scr, &cfg, &fake, "Connected #0");
    } else if (!strcmp(kind, "hud") || !strcmp(kind, "fp") || !strcmp(kind, "reload") || !strcmp(kind, "ads") ||
               !strcmp(kind, "sniper") || !strcmp(kind, "knife") || !strcmp(kind, "knife_insp") ||
               !strcmp(kind, "knife_draw") || !strcmp(kind, "util") || !strcmp(kind, "inspect") || !strcmp(kind, "insp_r") ||
               !strcmp(kind, "spawn") || !strcmp(kind, "site")) {
        int wid = !strcmp(kind, "sniper") ? WEAP_AWP :
                  (!strcmp(kind, "knife") || !strcmp(kind, "knife_insp") || !strcmp(kind, "knife_draw")) ? WEAP_KNIFE : atoi(arg);
        if (wid <= 0 || !strcmp(kind, "ads") || !strcmp(kind, "util") || !strcmp(kind, "hud") || !strcmp(kind, "spawn") || !strcmp(kind, "site")) wid = WEAP_AK47;
        ClientWorld hw = { 0 }; hw.held_nade = -1;
        map_load(&hw.map, 0); map_mesh_build(&hw.map);
        Camera3D cam; setup_scene_cam(&hw.map, &cam);
        if (!strcmp(kind, "spawn") && hw.map.spawn_count > 0) {
            int si = atoi(arg) % hw.map.spawn_count;
            SpawnPoint sp = hw.map.spawns[si];
            cam.position = (Vector3){ sp.x, sp.y + 1.58f, sp.z };
            cam.target = (Vector3){ sp.x + sinf(sp.yaw) * 10.0f, sp.y + 1.45f, sp.z + cosf(sp.yaw) * 10.0f };
        } else if (!strcmp(kind, "site")) {
            int si = atoi(arg) & 1;
            BombSite bs = hw.map.sites[si];
            cam.position = (Vector3){ bs.x, bs.y + 2.2f, bs.z };
            cam.target = (Vector3){ bs.x + 8.0f, bs.y + 1.4f, bs.z - 6.0f };
        } else if (!strcmp(kind, "hud") && hw.map.spawn_count > 0) {
            SpawnPoint sp = hw.map.spawns[0];
            cam.position = (Vector3){ sp.x, sp.y + 1.58f, sp.z };
            cam.target = (Vector3){ sp.x + sinf(sp.yaw) * 10.0f, sp.y + 1.45f, sp.z + cosf(sp.yaw) * 10.0f };
        }
        if (!strcmp(kind, "ads")) cam.fovy = weapon_def(wid)->ads_fov;
        if (!strcmp(kind, "sniper")) cam.fovy = 22.0f;
        if (!strcmp(kind, "util")) {
            hw.nades[0] = (ViewNade){ .active = 1, .type = NADE_SMOKE,   .state = NSTATE_SMOKE, .x = 53.0f, .y = 0.2f, .z = 52.0f };
            hw.nades[1] = (ViewNade){ .active = 1, .type = NADE_MOLOTOV, .state = NSTATE_FIRE,  .x = 61.0f, .y = 0.2f, .z = 55.0f };
        }
        shader_world_update(hw.map.theme, cfg.sky_style, cfg.quality, cam.position);
        ClearBackground(theme_sky_color(hw.map.theme));
        BeginMode3D(cam);
        shader_world_draw_sky(hw.map.theme, cfg.sky_style, cam.position);
        map_mesh_draw(&hw.map, cfg.quality, 1.4f);
        if (!strcmp(kind, "util")) render_draw_nades(&hw, cam.position, 1.4f);
        EndMode3D();

        GunAnimState ga = { 0 }; ga.optic_color = cfg.optic_color;
        if (!strcmp(kind, "reload")) ga.reload_t = 0.44f;
        if (!strcmp(kind, "ads")) ga.ads_blend = 1.0f;
        if (!strcmp(kind, "sniper")) ga.ads_blend = 1.0f;
        if (!strcmp(kind, "knife_insp")) ga.inspect_t = 0.62f;
        if (!strcmp(kind, "knife_draw")) ga.equip_t = 0.62f;
        if (!strcmp(kind, "inspect")) ga.inspect_t = 0.64f; // Left-side sheen + mag check
        if (!strcmp(kind, "insp_r"))  ga.inspect_t = 0.28f; // Flipped right ejection-port + bolt check
        if (strcmp(kind, "util") != 0) gun_draw_viewmodel(wid, &ga, mc_skin_get(cfg.name));
        if (!strcmp(kind, "sniper")) hud_draw_sniper_scope(W, H, 1, 0, 0);

        if (!strcmp(kind, "hud") || !strcmp(kind, "spawn") || !strcmp(kind, "site")) {
            hw.online = 1; hw.my_id = 0; hw.server_tick_rate = 30; hw.game_mode = MODE_DEFUSE;
            hw.time_left = 104.0f; hw.score_t = 6; hw.score_ct = 5; hw.money = 4750; hw.armor = 100; hw.helmet = 1;
            hw.local.alive = 1; hw.local.hp = 100; hw.local.weapon = WEAP_AK47;
            hw.local.primary_weap = WEAP_AK47; hw.local.secondary_weap = WEAP_GLOCK;
            hw.local.ammo[WEAP_AK47] = 30; hw.local.reserve[WEAP_AK47] = 90;
            hw.local.x = cam.position.x; hw.local.y = cam.position.y - 1.58f; hw.local.z = cam.position.z;
            hw.cam_yaw = atan2f(cam.target.x - cam.position.x, cam.target.z - cam.position.z);
            hw.nades_inv[0] = 1; hw.nades_inv[1] = 1; hw.nades_inv[2] = 1; hw.nades_inv[3] = 1;
            static const char *NM[10] = { "Notch","Alex","Steve","jeb_","Etho","Mumbo","Grumm","Herobrine","Dinnerbone","Sparklez" };
            for (int i = 0; i < 10; i++) {
                hw.players[i].active = 1; hw.players[i].alive = (i != 2 && i != 7);
                hw.players[i].team = (i < 5) ? TEAM_T : TEAM_CT; hw.players[i].hp = (uint8_t)(i == 1 ? 38 : 100);
                hw.players[i].has_bomb = (i == 0); snprintf(hw.players[i].name, NAME_LEN, "%s", NM[i]);
            }
            hud_draw(&hw, &cfg, 0, 0);
        } else {
            hw.local.x = cam.position.x; hw.local.y = cam.position.y - 1.58f; hw.local.z = cam.position.z;
            hw.cam_yaw = atan2f(cam.target.x - cam.position.x, cam.target.z - cam.position.z);
            hw.local.hp = 100; hw.has_bomb = 1; hw.game_mode = MODE_DEFUSE; hw.bomb_state = BOMB_CARRIED;
            hud_draw_radar(&hw, 20, 20, 200);
            ui_text_shadow(TextFormat("OpenMCFPS v6.0 视图[%s]: %s  (Ultra+ 1024 精雕枪模)", kind, lang_weapon_name(wid)), 240, 24, 24, GOLD);
        }
        map_mesh_shutdown();
    } else if (!strcmp(kind, "skin")) {
        panorama_draw(0.5f, 72.0f);
        Camera3D cam = { { 0.0f, 1.45f, 5.2f }, { 0.0f, 0.96f, 0.0f }, { 0, 1, 0 }, 42.0f, CAMERA_PERSPECTIVE };
        shader_world_update(THEME_ICE, 0, cfg.quality, cam.position);
        BeginMode3D(cam);
        McAnim p0 = { 1.1f, 0.98f, 0.0f, 0.5f, 0.0f, 0.85f, 0.0f, 0, 0, WEAP_AK47, 0, 0, 1, 1, 0, 0.0f };
        McAnim p1 = { 0.4f, 0.35f, 0.0f, 0.5f, 0.0f, 0.0f, 0.72f, 1, 0, WEAP_M4A1S, 1, 0, 1, 1, 0, 0.0f };
        McAnim p2 = { 0.8f, 0.85f, 0.0f, 0.5f, 0.45f, -0.6f, 0.0f, 0, 1, WEAP_AWP, 0, 0, 1, 1, 0, 0.0f };
        McAnim p3 = { 0.6f, 0.70f, 0.0f, 1.2f, 0.0f, 0.0f, 0.0f, 0, 0, WEAP_KNIFE, 0, 0, 1, 1, 1, 0.0f };
        mc_draw_player(mc_skin_get(cfg.name), (Vector3){ -2.25f, 0, 0 },  0.55f, &p0);
        mc_draw_player(mc_skin_get(cfg.name), (Vector3){ -0.75f, 0, 0 },  0.45f, &p1);
        mc_draw_player(mc_skin_get(cfg.name), (Vector3){  0.75f, 0.25f, 0 }, -0.35f, &p2);
        mc_draw_player(mc_skin_get(cfg.name), (Vector3){  2.25f, 0, 0 },  2.75f, &p3);
        EndMode3D();
        ui_text_shadow(TextFormat("OpenMCFPS v5.5 无缝关节动作强化版: %s", cfg.name), 32, 24, 24, GOLD);
    } else if (!strcmp(kind, "map") || !strcmp(kind, "rain") || !strcmp(kind, "sunset")) {
        int mi = atoi(arg);
        int wmode = !strcmp(kind, "rain") ? 3 : (!strcmp(kind, "sunset") ? 2 : 0);
        ClientWorld hw = { 0 }; map_load(&hw.map, mi); map_mesh_build(&hw.map);
        if (mi == 1) gc_spawn_aim_botz(&hw);
        float cs = MAP_CS(&hw.map), cx = hw.map.w * cs * 0.5f, cz = hw.map.h * cs * 0.5f;
        Camera3D cam = (!strcmp(kind, "map"))
            ? (Camera3D){ { cx - 10.0f, mi == 0 ? 100.0f : 42.0f, cz + (mi == 0 ? 85.0f : 38.0f) }, { cx, 0.0f, cz - 2.0f }, { 0, 1, 0 }, 54.0f, CAMERA_PERSPECTIVE }
            : (Camera3D){ { hw.map.spawns[0].x, hw.map.spawns[0].y + 2.2f, hw.map.spawns[0].z },
                          { hw.map.spawns[0].x + 18.0f, hw.map.spawns[0].y + 1.8f, hw.map.spawns[0].z + 8.0f }, { 0, 1, 0 }, 72.0f, CAMERA_PERSPECTIVE };
        EndTextureMode();
        if (shader_shadow_begin(hw.map.theme, wmode, cam.target, 4)) {
            voxel_map_draw_shadow();
            shader_shadow_end();
        }
        BeginTextureMode(rt);
        shader_world_update(hw.map.theme, wmode, 4, cam.position);
        ClearBackground(theme_sky_color(hw.map.theme));
        BeginMode3D(cam);
        shader_world_draw_sky(hw.map.theme, wmode, cam.position);
        map_mesh_draw(&hw.map, 4, 1.0f);
        shader_world_draw_weather(hw.map.theme, wmode, cam.position);
        if (mi == 1) {
            for (int i = 1; i <= 8; i++) {
                McAnim ma = { 0.0f, 0.0f, 0.0f, 0.5f, 0.0f, 0.0f, 0.0f, 0, 0, WEAP_AK47, 1, 0, 1, 0, 0, 0.0f };
                mc_draw_player(mc_skin_get(hw.players[i].name), (Vector3){ hw.players[i].x, hw.players[i].y, hw.players[i].z }, hw.players[i].yaw, &ma);
            }
        }
        EndMode3D();
        hw.local.x = hw.map.spawns[0].x; hw.local.z = hw.map.spawns[0].z; hw.game_mode = MODE_DEFUSE;
        hud_draw_radar(&hw, W - 260, 20, 240);
        ui_text_shadow(TextFormat("OpenMCFPS v8.4 真3D体素光线追踪光影 (%s | 1.5x地图)", kind), 28, 22, 26, GOLD);
        map_mesh_shutdown();
    }

    EndTextureMode();
    Image img = LoadImageFromTexture(rt.texture); ImageFlipVertical(&img);
    ExportImage(img, out_png); UnloadImage(img); UnloadRenderTexture(rt);
    panorama_shutdown(); render_shutdown(); ui_core_shutdown(); font_ui_shutdown();
    CloseWindow();
    return 0;
}
