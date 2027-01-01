// OpenMCFPS v3.5 client entry: native borderless fullscreen, Win32 IME isolation, CS2 economy & utility loop.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "raylib.h"
#include "rlgl.h"
#include "avatar.h"
#include "app_paths.h"
#include "audio.h"
#include "config.h"
#include "custom_map.h"
#include "display.h"
#include "font_ui.h"
#include "game_client.h"
#include "gun_models.h"
#include "hud.h"
#include "lang.h"
#include "mc_skin.h"
#include "menu.h"
#include "net_client.h"
#include "panorama.h"
#include "render.h"
#include "server_thread.h"
#include "spectator.h"
#include "textures.h"
#include "ui_core.h"
#include "viewer.h"
#include "weapons.h"

#define CONFIG_PATH "openmcfps.ini"

static ClientConfig cfg;
static ClientWorld  world;
static UiScreen     screen = SCR_MAIN;
static int          show_debug = 0;

static void enter_play(void)
{
    screen = SCR_PLAYING;
    DisableCursor();
    display_set_gameplay_ime(1);
}

static void open_menu(UiScreen target)
{
    screen = target;
    EnableCursor();
    display_set_gameplay_ime(0);
}

static void leave_game(void)
{
    net_disconnect();
    srv_thread_stop();
    open_menu(SCR_MAIN);
}

static void start_join(const char *host, int port, const char *name)
{
    srv_thread_stop();
    gc_init_online(&world, 0, (uint8_t)cfg.primary_weap, (uint8_t)cfg.secondary_weap);
    net_set_sim(cfg.sim_lag_ms, cfg.sim_loss_pct);
    net_connect(host, port, name);
    enter_play();
}

static void start_host(void)
{
    SrvConfig sc = {
        cfg.port, NULL, cfg.host_map, cfg.host_bots,
        cfg.host_mode == MODE_DEFUSE ? DEFAULT_ROUND_LIM : DEFAULT_FRAG_LIM,
        DEFAULT_TIME_LIM, cfg.host_mode, 0, "plugins"
    };
    if (srv_thread_start(&sc) != 0) return;
    gc_init_online(&world, cfg.host_map, (uint8_t)cfg.primary_weap, (uint8_t)cfg.secondary_weap);
    net_set_sim(cfg.sim_lag_ms, cfg.sim_loss_pct);
    net_connect("127.0.0.1", cfg.port, cfg.name);
    enter_play();
}

static void apply_settings(void)
{
    audio_set_volume(cfg.volume);
    net_set_sim(cfg.sim_lag_ms, cfg.sim_loss_pct);
    lang_set((LangId)cfg.lang);
    mc_skin_request(cfg.name);
    textures_set_quality(cfg.quality);
    gun_models_set_quality(cfg.quality);
    if (cfg.avatar_path[0]) avatar_load_custom(cfg.avatar_path);
    display_set_fullscreen(cfg.fullscreen);
    config_save(&cfg, CONFIG_PATH);
}

static uint16_t sample_inputs(void)
{
    uint16_t b = 0;
    if (IsKeyDown(KEY_W)) b |= BTN_FWD;
    if (IsKeyDown(KEY_S)) b |= BTN_BACK;
    if (IsKeyDown(KEY_A)) b |= BTN_LEFT;
    if (IsKeyDown(KEY_D)) b |= BTN_RIGHT;
    if (IsKeyDown(KEY_SPACE)) b |= BTN_JUMP;
    if (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_C)) b |= BTN_CROUCH;
    if (IsKeyDown(KEY_LEFT_SHIFT)) b |= BTN_WALK;
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) b |= BTN_FIRE;
    if (IsKeyPressed(KEY_R)) b |= BTN_RELOAD;
    if (IsKeyDown(KEY_E)) b |= BTN_USE;
    if (IsKeyPressed(KEY_F)) b |= BTN_INSPECT;
    if (IsKeyPressed(KEY_G)) b |= BTN_DROP;

    // Optional RMB ADS for EVERY firearm (3D rail-mounted reflex sight OR 4x/8x sniper scope!)
    const WeaponDef *wd = weapon_def(world.local.weapon);
    if (wd->optic == OPTIC_SNIPER) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) world.scope_stage = (world.scope_stage + 1) % 3;
        if (world.scope_stage > 0) b |= BTN_ALTFIRE;
    } else if (wd->optic == OPTIC_REFLEX) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) world.scope_stage = !world.scope_stage;
        if (world.scope_stage > 0) b |= BTN_ALTFIRE;
    } else {
        world.scope_stage = 0;
        if (world.local.weapon == WEAP_KNIFE && (IsMouseButtonDown(MOUSE_BUTTON_RIGHT) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))) b |= BTN_ALTFIRE;
    }

    // Guaranteed zero-drop instant weapon switches (1/2/3/4/Q/Scroll -> reliable MSG_SWITCH_WEAP) & 5/6/7/8 grenades!
    if (world.held_nade >= 0) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && world.nades_inv[world.held_nade] > 0) {
            gc_throw_nade(&world, (uint8_t)world.held_nade);
            world.held_nade = -1; world.equip_t = 1.0f;
        }
        b &= (uint16_t)~(BTN_FIRE | BTN_ALTFIRE | BTN_RELOAD);
        world.scope_stage = 0;
    }
    if (IsKeyPressed(KEY_ONE) && world.local.primary_weap != 255) gc_request_switch(&world, world.local.primary_weap);
    else if (IsKeyPressed(KEY_TWO))   gc_request_switch(&world, world.local.secondary_weap);
    else if (IsKeyPressed(KEY_THREE)) gc_request_switch(&world, WEAP_KNIFE);
    else if (IsKeyPressed(KEY_FOUR) && world.has_bomb) gc_request_switch(&world, WEAP_C4);
    else if (IsKeyPressed(KEY_FIVE) && world.nades_inv[NADE_HE] > 0)      { world.held_nade = NADE_HE; world.equip_t = 1.0f; world.scope_stage = 0; }
    else if (IsKeyPressed(KEY_SIX) && world.nades_inv[NADE_FLASH] > 0)    { world.held_nade = NADE_FLASH; world.equip_t = 1.0f; world.scope_stage = 0; }
    else if (IsKeyPressed(KEY_SEVEN) && world.nades_inv[NADE_SMOKE] > 0)  { world.held_nade = NADE_SMOKE; world.equip_t = 1.0f; world.scope_stage = 0; }
    else if (IsKeyPressed(KEY_EIGHT) && world.nades_inv[NADE_MOLOTOV] > 0){ world.held_nade = NADE_MOLOTOV; world.equip_t = 1.0f; world.scope_stage = 0; }
    else if (IsKeyPressed(KEY_Q))     { if (world.held_nade >= 0) { world.held_nade = -1; world.equip_t = 1.0f; } else gc_request_switch(&world, world.last_weapon); }
    else {
        float wh = GetMouseWheelMove();
        if (wh != 0.0f) {
            int cur = world.local.weapon;
            if (cur == world.local.primary_weap) gc_request_switch(&world, world.local.secondary_weap);
            else if (cur == world.local.secondary_weap) gc_request_switch(&world, WEAP_KNIFE);
            else if (cur == WEAP_KNIFE && world.has_bomb) gc_request_switch(&world, WEAP_C4);
            else if (world.local.primary_weap != 255) gc_request_switch(&world, world.local.primary_weap);
            else gc_request_switch(&world, world.local.secondary_weap);
        }
    }
    return b;
}

int main(int argc, char **argv)
{
    app_paths_init();
    const char *v_kind = NULL, *v_arg = "0", *v_shot = "shot.png";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--viewer") && i + 1 < argc) {
            v_kind = argv[++i];
            if (i + 1 < argc && argv[i + 1][0] != '-') v_arg = argv[++i];
        } else if (!strcmp(argv[i], "--shot") && i + 1 < argc) v_shot = argv[++i];
    }
    if (v_kind) return viewer_run(v_kind, v_arg, v_shot);

    config_load(&cfg, CONFIG_PATH);
    lang_set((LangId)cfg.lang);

    const char *cli_host = NULL; int cli_solo = 0, cli_host_srv = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--connect") && i + 1 < argc) cli_host = argv[++i];
        else if (!strcmp(argv[i], "--port") && i + 1 < argc) cfg.port = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--name") && i + 1 < argc) snprintf(cfg.name, NAME_LEN, "%s", argv[++i]);
        else if (!strcmp(argv[i], "--map") && i + 1 < argc) cfg.host_map = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--bots") && i + 1 < argc) cfg.host_bots = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--solo")) cli_solo = 1;
        else if (!strcmp(argv[i], "--host")) cli_host_srv = 1;
    }

    display_init(cfg.fullscreen, "OpenMCFPS");
    display_set_gameplay_ime(0);

    font_ui_init(); ui_core_init(); render_init(); textures_set_quality(cfg.quality); gun_models_set_quality(cfg.quality); panorama_init(); audio_init(cfg.volume);
    vcol_load("dust2"); vcol_load("aim_botz");
    mc_skin_request(cfg.name);
    if (cfg.avatar_path[0]) avatar_load_custom(cfg.avatar_path);
    if (net_init() != 0) TraceLog(LOG_WARNING, "[client] enet init failed");

    if (cli_host) { snprintf(cfg.last_host, sizeof cfg.last_host, "%s", cli_host); start_join(cli_host, cfg.port, cfg.name); }
    else if (cli_host_srv) start_host();
    else if (cli_solo) { gc_init_offline(&world, 1, (uint8_t)cfg.primary_weap, (uint8_t)cfg.secondary_weap); enter_play(); }

    int quit = 0;
    while (!quit && !WindowShouldClose()) {
        float dt = GetFrameTime();
        display_begin_frame();
        net_poll(); mc_skin_poll();

        int drop_idx = -1;
        if (screen != SCR_PLAYING && custom_map_poll_drop(&drop_idx) && drop_idx >= 0) {
            cfg.host_map = drop_idx;
            if (screen == SCR_MAIN) screen = SCR_HOST;
        }
        // Global F11 / Alt+Enter borderless fullscreen toggle (zero click offset, crisp IME!)
        if (IsKeyPressed(KEY_F11) || ((IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT)) && IsKeyPressed(KEY_ENTER))) {
            display_toggle_fullscreen();
            cfg.fullscreen = display_is_fullscreen();
        }

        int in_match = (screen == SCR_PLAYING || screen == SCR_PAUSED ||
                       (screen == SCR_BUY && (world.online || world.players[0].active)) ||
                       (screen == SCR_SETTINGS && (world.online || world.players[0].active)));

        if (screen == SCR_PLAYING) {
            if (IsKeyPressed(KEY_ESCAPE)) open_menu(SCR_PAUSED);
            else if (IsKeyPressed(KEY_B)) open_menu(SCR_BUY);
            if (IsKeyPressed(KEY_F3)) show_debug = !show_debug;
            if (IsKeyPressed(KEY_P)) { cfg.sky_style = (cfg.sky_style + 1) % 6; audio_play(SFX_UI_SWITCH, 0.45f); }
            if (IsKeyPressed(KEY_M)) spectator_toggle_manual(&world);
            if (!world.online && world.map.index == 1) {
                if (IsKeyPressed(KEY_K)) { world.botz_move = !world.botz_move; audio_play(SFX_CLICK, 0.45f); }
                if (IsKeyPressed(KEY_L)) { world.botz_armor = !world.botz_armor; audio_play(SFX_CLICK, 0.45f); }
                if (IsKeyPressed(KEY_J)) { world.botz_dist_idx = (world.botz_dist_idx + 1) % 3; audio_play(SFX_CLICK, 0.45f); }
            }
            if (IsKeyPressed(KEY_F4)) {
                cfg.sim_lag_ms = cfg.sim_lag_ms == 0 ? 150 : 0;
                cfg.sim_loss_pct = cfg.sim_lag_ms > 0 ? 5 : 0;
                net_set_sim(cfg.sim_lag_ms, cfg.sim_loss_pct); show_debug = 1;
            }
            Vector2 md = GetMouseDelta();
            const WeaponDef *wd = weapon_def(world.local.weapon);
            float smul = 1.0f;
            if (wd->optic == OPTIC_SNIPER && world.scope_stage == 2) smul = 0.22f * cfg.ads_sens_mult;
            else if (wd->optic == OPTIC_SNIPER && world.scope_stage == 1) smul = 0.44f * cfg.ads_sens_mult;
            else if (world.scope_stage > 0) smul = cfg.ads_sens_mult;
            float sens = cfg.sensitivity * smul;
            spectator_update(&world, dt, md.x, md.y, cfg.sensitivity);
            if (world.spec_active) {
                gc_update(&world, dt, 0, world.cam_yaw, world.cam_pitch);
            } else {
                uint16_t btns = sample_inputs();
                gc_update(&world, dt, btns, world.cam_yaw - md.x * sens, world.cam_pitch - md.y * sens);
            }
        } else if (in_match) {
            if (world.online) gc_update(&world, dt, 0, world.cam_yaw, world.cam_pitch);
            if (IsKeyPressed(KEY_ESCAPE) || (screen == SCR_BUY && IsKeyPressed(KEY_B))) enter_play();
        }

        BeginDrawing();
        if (in_match) {
            render_world(&world, &cfg, (float)GetTime());
            hud_draw(&world, &cfg, show_debug, screen == SCR_PLAYING && IsKeyDown(KEY_TAB));
            rlDrawRenderBatchActive(); rlEnableDepthTest(); rlEnableDepthMask();
        }
        if (screen != SCR_PLAYING) {
            int need_2d_overlay = in_match && (screen != SCR_SKIN);
            if (need_2d_overlay) { rlDrawRenderBatchActive(); rlDisableDepthTest(); rlDisableDepthMask(); }
            ui_core_begin_frame();
            MenuAction act = menu_update_draw(&screen, &cfg, &world, net_state_text());
            if (need_2d_overlay) { rlDrawRenderBatchActive(); rlEnableDepthTest(); rlEnableDepthMask(); }
            if (act == ACT_JOIN) { config_save(&cfg, CONFIG_PATH); start_join(cfg.last_host, cfg.port, cfg.name); }
            else if (act == ACT_HOST) { config_save(&cfg, CONFIG_PATH); start_host(); }
            else if (act == ACT_SOLO) { gc_init_offline(&world, 1, (uint8_t)cfg.primary_weap, (uint8_t)cfg.secondary_weap); enter_play(); }
            else if (act == ACT_RESUME) enter_play();
            else if (act == ACT_RECONNECT) start_join(cfg.last_host, cfg.port, cfg.name);
            else if (act == ACT_DISCONNECT) leave_game();
            else if (act == ACT_SAVE_SETTINGS) apply_settings();
            else if (act == ACT_APPLY_LOADOUT) {
                config_save(&cfg, CONFIG_PATH);
                if (in_match) gc_buy_item(&world, cfg.pending_buy_item);
            } else if (act == ACT_TOGGLE_SPEC) {
                spectator_toggle_manual(&world);
                enter_play();
            } else if (act == ACT_QUIT) quit = 1;
        }
        custom_map_draw_toast();
        EndDrawing();
    }

    display_set_gameplay_ime(0);
    config_save(&cfg, CONFIG_PATH);
    srv_thread_stop(); net_shutdown(); audio_shutdown(); panorama_shutdown(); render_shutdown(); ui_core_shutdown(); font_ui_shutdown();
    CloseWindow();
    return 0;
}
