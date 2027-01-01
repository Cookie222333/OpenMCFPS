#include "editor_io.h"
#include "editor_ops.h"
#include "editor_proj.h"
#include "editor_ui.h"
#include "mc_jar.h"
#include "voxel_col.h"
#include "voxel_map.h"
#include "win_ime.h"
#include "display.h"
#include "font_ui.h"
#include "app_paths.h"
#include "ui_core.h"
#include "shader_world.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static void rebuild_map_mesh(const EditorMap *em)
{
    if (em && em->loaded) voxel_map_load_mem(em->sx, em->sy, em->sz, em->ox, em->oy, em->oz, em->scale, em->data);
}

static void reset_cam_for_map(const EditorMap *em, Vector3 *cam_pos, float *yaw, float *pitch)
{
    if (em->spawn_t_n > 0) *cam_pos = (Vector3){ em->spawn_t[0][0], em->spawn_t[0][1] + 2.8f, em->spawn_t[0][2] };
    else *cam_pos = (Vector3){ em->ox + em->sx * em->scale * 0.5f, em->oy + 6.0f, em->oz + em->sz * em->scale * 0.5f };
    *yaw = 0.0f; *pitch = -0.22f;
}

static void enter_project(EditorMap *em, EdUndoStack *undo, EditorUiState *ui, EdProjectHub *hub,
                          int *in_hub, const char *saved_path, Vector3 *cam_pos, float *yaw, float *pitch)
{
    ed_undo_clear(undo);
    ui->has_pos1 = ui->has_pos2 = 0; ui->pause_menu = 0; ui->show_help = 0; ui->cursor_mode = 0;
    rebuild_map_mesh(em);
    reset_cam_for_map(em, cam_pos, yaw, pitch);
    char odir[160] = { 0 };
    if (!saved_path || !saved_path[0]) {
        ed_map_export(em, odir, (int)sizeof odir);
        char pbuf[256]; snprintf(pbuf, sizeof pbuf, "%s/%s.omcv", odir[0] ? odir : "exports", em->code);
        ed_proj_record(hub, em->code, pbuf, em->sx, em->sy, em->sz, em->theme);
    } else {
        ed_proj_record(hub, em->code, saved_path, em->sx, em->sy, em->sz, em->theme);
    }
    *in_hub = 0;
    DisableCursor();
    char msg[128]; snprintf(msg, sizeof msg, "项目 [%s] 已就绪 | [Alt]切点位  [0]选区  [ESC]菜单", em->code);
    ed_ui_toast(ui, msg);
}

static void draw_marker_pillar(float x, float y, float z, Color col, int is_site)
{
    float r = is_site ? 0.55f : 0.35f, h = is_site ? 3.2f : 2.2f;
    DrawCylinder((Vector3){ x, y, z }, r, r, h, 12, (Color){ col.r, col.g, col.b, 150 });
    DrawCylinderWires((Vector3){ x, y, z }, r + 0.05f, r + 0.05f, h, 12, col);
    if (is_site) DrawCircle3D((Vector3){ x, y + 0.08f, z }, 3.2f, (Vector3){ 1, 0, 0 }, 90.0f, col);
}

static void draw_marker_tag(Camera3D cam, float x, float y, float z, const char *txt, Color col)
{
    Vector3 fwd = { cam.target.x - cam.position.x, cam.target.y - cam.position.y, cam.target.z - cam.position.z };
    Vector3 to  = { x - cam.position.x, y - cam.position.y, z - cam.position.z };
    if (fwd.x * to.x + fwd.y * to.y + fwd.z * to.z <= 0.5f) return;
    Vector2 sp = GetWorldToScreen((Vector3){ x, y, z }, cam);
    if (sp.x < 0 || sp.y < 0 || sp.x > GetScreenWidth() || sp.y > GetScreenHeight()) return;
    int tw = ui_measure(txt, 14);
    DrawRectangle((int)sp.x - tw / 2 - 4, (int)sp.y - 9, tw + 8, 18, (Color){ 16, 20, 28, 195 });
    ui_text_shadow(txt, (int)sp.x - tw / 2, (int)sp.y - 7, 14, col);
}

static void cycle_tactical_mode(EditorUiState *ui)
{
    static const int ORD[5] = { ED_MODE_SPAWN_T, ED_MODE_SPAWN_CT, ED_MODE_SITE_A, ED_MODE_SITE_B, ED_MODE_BLOCK };
    static const char *MSG[5] = {
        "[Alt] T 出生点 (右键添加 / 左键删除)", "[Alt] CT 出生点 (右键添加 / 左键删除)",
        "[Alt] A 包点 (右键设置 / 左键清除)", "[Alt] B 包点 (右键设置 / 左键清除)", "[Alt] 返回方块编辑"
    };
    int cur = -1;
    for (int i = 0; i < 5; i++) if (ui->mode == ORD[i]) { cur = i; break; }
    int nxt = (cur + 1) % 5;
    ui->mode = ORD[nxt];
    if (ui->mode == ED_MODE_BLOCK && ui->hotbar_slot == 9) ui->hotbar_slot = 0;
    ed_ui_toast(ui, MSG[nxt]);
}

int main(int argc, char **argv)
{
    app_paths_init();
    const char *shot_path = NULL;
    for (int i = 1; i < argc; i++)
        if (!strcmp(argv[i], "--shot") && i + 1 < argc) shot_path = argv[++i];

    win_dpi_enable_native();
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(shot_path ? 1600 : 1440, shot_path ? 900 : 840, "OpenMCFPS 开发者地图制作工具 (MC全方块 · CozyUI+)");
    SetExitKey(KEY_NULL); SetTargetFPS(0);
    font_ui_init(); ui_core_init(); shader_world_init(); mc_jar_init();

    EditorMap em; memset(&em, 0, sizeof em);
    EdUndoStack undo; memset(&undo, 0, sizeof undo);
    EditorUiState ui; ed_ui_init(&ui);
    EdProjectHub hub; ed_proj_init(&hub);

    int in_hub = 1, quit = 0, shot_frames = 0;
    Vector3 cam_pos = { 0, 6, 0 }; float yaw = 0.0f, pitch = -0.22f;

    while (!quit && !WindowShouldClose()) {
        float dt = GetFrameTime(); if (dt > 0.05f) dt = 0.05f;
        if (IsKeyPressed(KEY_F11)) display_toggle_fullscreen();

        // Allow dragging any .omcv file directly into editor window to open & record it!
        if (IsFileDropped()) {
            FilePathList fl = LoadDroppedFiles();
            for (unsigned int i = 0; i < fl.count; i++) {
                if (ed_map_load_path(&em, fl.paths[i])) {
                    enter_project(&em, &undo, &ui, &hub, &in_hub, fl.paths[i], &cam_pos, &yaw, &pitch);
                    break;
                }
            }
            UnloadDroppedFiles(fl);
        }

        if (in_hub) {
            win_ime_set_gameplay(GetWindowHandle(), hub.name_focus ? 0 : 1);
            if (!hub.name_focus && IsKeyPressed(KEY_ESCAPE)) quit = 1;
            BeginDrawing();
            ed_proj_draw(&hub);
            EndDrawing();
            if (hub.quit_req) quit = 1;
            if (hub.create_req) {
                hub.create_req = 0;
                static const int SZ[3][3] = { {48,24,48}, {64,28,64}, {96,32,96} };
                int si = hub.size_preset % 3;
                ed_map_create_flat(&em, hub.new_name[0] ? hub.new_name : "my_map", SZ[si][0], SZ[si][1], SZ[si][2]);
                em.theme = hub.theme_idx % 4;
                enter_project(&em, &undo, &ui, &hub, &in_hub, NULL, &cam_pos, &yaw, &pitch);
            } else if (hub.import_req) {
                hub.import_req = 0;
                char mp[512] = { 0 };
                if (win_pick_map_file(mp, (int)sizeof mp) && ed_map_load_path(&em, mp))
                    enter_project(&em, &undo, &ui, &hub, &in_hub, mp, &cam_pos, &yaw, &pitch);
            } else if (hub.open_req >= 0 && hub.open_req < hub.count) {
                int idx = hub.open_req; hub.open_req = -1;
                if (ed_map_load_path(&em, hub.items[idx].omcv_path))
                    enter_project(&em, &undo, &ui, &hub, &in_hub, hub.items[idx].omcv_path, &cam_pos, &yaw, &pitch);
            }
            if (shot_path && ++shot_frames >= 3) { TakeScreenshot(shot_path); break; }
            continue;
        }

        win_ime_set_gameplay(GetWindowHandle(), (!ui.cursor_mode || !ui.search_focus) ? 1 : 0);
        ed_ui_handle_text_input(&ui);
        int ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
        if (IsKeyPressed(KEY_F1)) { ui.show_help = !ui.show_help; if (ui.show_help) EnableCursor(); else if (!ui.cursor_mode && !ui.pause_menu) DisableCursor(); }
        if (IsKeyPressed(KEY_ESCAPE)) {
            if (ui.search_focus) ui.search_focus = 0;
            else if (ui.show_help) { ui.show_help = 0; if (!ui.cursor_mode && !ui.pause_menu) DisableCursor(); }
            else if (ui.cursor_mode && !ui.pause_menu) { ui.cursor_mode = 0; DisableCursor(); }
            else { ui.pause_menu = !ui.pause_menu; if (ui.pause_menu) EnableCursor(); else DisableCursor(); }
        }
        if (!ui.pause_menu && !ui.show_help && !ui.search_focus) {
            if (IsKeyPressed(KEY_TAB) || (!ctrl && IsKeyPressed(KEY_E))) { ui.cursor_mode = !ui.cursor_mode; if (ui.cursor_mode) EnableCursor(); else DisableCursor(); }
            if (IsKeyPressed(KEY_LEFT_ALT) || IsKeyPressed(KEY_RIGHT_ALT)) cycle_tactical_mode(&ui);
            if (IsKeyPressed(KEY_R)) ui.sel_shape = (ui.sel_shape + 1) % VSHAPE_COUNT;
            if (IsKeyPressed(KEY_F) && ui.has_pos1 && ui.has_pos2) ui.action = ED_ACT_FILL_SOLID;
            if (IsKeyPressed(KEY_H) && ui.has_pos1 && ui.has_pos2) ui.action = ED_ACT_FILL_WALLS;
            if (IsKeyPressed(KEY_X) && ui.has_pos1 && ui.has_pos2) ui.action = ED_ACT_FILL_CLEAR;
            for (int k = 0; k < 9; k++) if (IsKeyPressed(KEY_ONE + k)) ed_ui_select_slot(&ui, k);
            if (IsKeyPressed(KEY_ZERO)) ed_ui_select_slot(&ui, 9);
        }
        if (ctrl && IsKeyPressed(KEY_S)) ui.action = ED_ACT_SAVE;
        if (ctrl && IsKeyPressed(KEY_E)) ui.action = ED_ACT_EXPORT;
        if (ctrl && IsKeyPressed(KEY_Z)) ui.action = ED_ACT_UNDO;
        if (ctrl && IsKeyPressed(KEY_Y)) ui.action = ED_ACT_REDO;

        int flying = (!ui.cursor_mode && !ui.pause_menu && !ui.show_help);
        if (flying) {
            float wheel = GetMouseWheelMove();
            if (wheel != 0.0f) ed_ui_select_slot(&ui, (ui.hotbar_slot + (wheel < 0 ? 1 : 9)) % 10);
            Vector2 md = GetMouseDelta(); yaw -= md.x * 0.0024f; pitch -= md.y * 0.0024f;
            if (pitch > 1.52f) pitch = 1.52f; if (pitch < -1.52f) pitch = -1.52f;
            float spd = (ctrl ? 34.0f : 13.0f) * dt;
            float fx = sinf(yaw), fz = cosf(yaw), rx = -cosf(yaw), rz = sinf(yaw);
            if (IsKeyDown(KEY_W)) { cam_pos.x += fx * spd; cam_pos.z += fz * spd; }
            if (IsKeyDown(KEY_S)) { cam_pos.x -= fx * spd; cam_pos.z -= fz * spd; }
            if (IsKeyDown(KEY_D)) { cam_pos.x += rx * spd; cam_pos.z += rz * spd; }
            if (IsKeyDown(KEY_A)) { cam_pos.x -= rx * spd; cam_pos.z -= rz * spd; }
            if (IsKeyDown(KEY_SPACE)) cam_pos.y += spd; if (IsKeyDown(KEY_LEFT_SHIFT)) cam_pos.y -= spd;
        }

        Vector3 dir = { cosf(pitch) * sinf(yaw), sinf(pitch), cosf(pitch) * cosf(yaw) };
        Camera3D cam = { cam_pos, { cam_pos.x + dir.x, cam_pos.y + dir.y, cam_pos.z + dir.z }, { 0, 1, 0 }, 74.0f, CAMERA_PERSPECTIVE };
        EdRayHit hit = ed_raycast(&em, cam_pos.x, cam_pos.y, cam_pos.z, dir.x, dir.y, dir.z, 40.0f);

        if (flying && em.loaded && hit.hit) {
            if (IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE)) {
                uint16_t c = ed_get(&em, hit.vx, hit.vy, hit.vz);
                if (VCELL_MAT(c) > 0) { int ds = (ui.hotbar_slot >= 9) ? 0 : ui.hotbar_slot; ui.hotbar[ds] = VCELL_MAT(c); ui.sel_shape = VCELL_SHAPE(c); ed_ui_select_slot(&ui, ds); }
            } else if (ui.mode == ED_MODE_BLOCK) {
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) { ed_ops_set_single(&em, &undo, hit.vx, hit.vy, hit.vz, 0); rebuild_map_mesh(&em); }
                else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) { ed_ops_set_single(&em, &undo, hit.vx + hit.nx, hit.vy + hit.ny, hit.vz + hit.nz, VCELL_MAKE(ui.sel_mat, ui.sel_shape)); rebuild_map_mesh(&em); }
            } else if (ui.mode == ED_MODE_SELECT) {
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) { ui.pos1[0]=hit.vx; ui.pos1[1]=hit.vy; ui.pos1[2]=hit.vz; ui.has_pos1=1; ed_ui_toast(&ui, "选区点 Pos1 已定"); }
                else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) { ui.pos2[0]=hit.vx; ui.pos2[1]=hit.vy; ui.pos2[2]=hit.vz; ui.has_pos2=1; ed_ui_toast(&ui, "选区点 Pos2 已定 (F填充/H墙体/X清空)"); }
            } else {
                float wx = em.ox + (hit.vx + hit.nx + 0.5f) * em.scale, wy = em.oy + (hit.vy + hit.ny) * em.scale + 0.05f, wz = em.oz + (hit.vz + hit.nz + 0.5f) * em.scale;
                if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
                    if (ui.mode == ED_MODE_SPAWN_T && em.spawn_t_n < ED_MAX_SPAWNS) { em.spawn_t[em.spawn_t_n][0]=wx; em.spawn_t[em.spawn_t_n][1]=wy; em.spawn_t[em.spawn_t_n][2]=wz; em.spawn_t_n++; em.dirty=1; ed_ui_toast(&ui, "已添加 T 出生点"); }
                    else if (ui.mode == ED_MODE_SPAWN_CT && em.spawn_ct_n < ED_MAX_SPAWNS) { em.spawn_ct[em.spawn_ct_n][0]=wx; em.spawn_ct[em.spawn_ct_n][1]=wy; em.spawn_ct[em.spawn_ct_n][2]=wz; em.spawn_ct_n++; em.dirty=1; ed_ui_toast(&ui, "已添加 CT 出生点"); }
                    else if (ui.mode == ED_MODE_SITE_A) { em.site_a[0]=wx; em.site_a[1]=wy; em.site_a[2]=wz; em.has_site_a=1; em.dirty=1; ed_ui_toast(&ui, "已设置 A 包点"); }
                    else if (ui.mode == ED_MODE_SITE_B) { em.site_b[0]=wx; em.site_b[1]=wy; em.site_b[2]=wz; em.has_site_b=1; em.dirty=1; ed_ui_toast(&ui, "已设置 B 包点"); }
                } else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    if (ui.mode == ED_MODE_SPAWN_T && ed_ops_remove_nearest_spawn(em.spawn_t, &em.spawn_t_n, wx, wy, wz, 3.5f)) { em.dirty=1; ed_ui_toast(&ui, "已删除 T 出生点"); }
                    else if (ui.mode == ED_MODE_SPAWN_CT && ed_ops_remove_nearest_spawn(em.spawn_ct, &em.spawn_ct_n, wx, wy, wz, 3.5f)) { em.dirty=1; ed_ui_toast(&ui, "已删除 CT 出生点"); }
                    else if (ui.mode == ED_MODE_SITE_A && em.has_site_a) { em.has_site_a=0; em.dirty=1; ed_ui_toast(&ui, "已清除 A 包点"); }
                    else if (ui.mode == ED_MODE_SITE_B && em.has_site_b) { em.has_site_b=0; em.dirty=1; ed_ui_toast(&ui, "已清除 B 包点"); }
                }
            }
        }

        int act = ui.action; ui.action = ED_ACT_NONE;
        if (act == ED_ACT_RESUME) { ui.pause_menu = 0; if (!ui.cursor_mode) DisableCursor(); }
        else if (act == ED_ACT_PROJECT_HUB) { in_hub = 1; EnableCursor(); }
        else if (act == ED_ACT_SAVE_QUIT) { char odir[160]={0}; ed_map_export(&em, odir, (int)sizeof odir); quit = 1; }
        else if (act == ED_ACT_QUIT) quit = 1;
        else if (act == ED_ACT_LOAD_JAR) {
            char jpath[512] = { 0 };
            if (win_pick_jar_file(jpath, (int)sizeof jpath)) { int n = mc_jar_load_file(jpath); if (n > 0) { rebuild_map_mesh(&em); ed_ui_toast(&ui, "已加载新 MC JAR 方块库!"); } }
        } else if (act == ED_ACT_SAVE || act == ED_ACT_EXPORT) {
            char odir[160] = { 0 };
            if (ed_map_export(&em, odir, (int)sizeof odir)) {
                char pbuf[256]; snprintf(pbuf, sizeof pbuf, "%s/%s.omcv", odir, em.code);
                ed_proj_record(&hub, em.code, pbuf, em.sx, em.sy, em.sz, em.theme);
                char m[200]; snprintf(m, sizeof m, "已保存并导出: %s (可直接拖进游戏导入!)", odir); ed_ui_toast(&ui, m);
            } else ed_ui_toast(&ui, "导出失败");
        } else if (act == ED_ACT_FILL_SOLID || act == ED_ACT_FILL_WALLS || act == ED_ACT_FILL_CLEAR) {
            if (ui.has_pos1 && ui.has_pos2) {
                int n = ed_ops_fill_box(&em, &undo, ui.pos1[0], ui.pos1[1], ui.pos1[2], ui.pos2[0], ui.pos2[1], ui.pos2[2], VCELL_MAKE(ui.sel_mat, ui.sel_shape), act==ED_ACT_FILL_SOLID?0:(act==ED_ACT_FILL_WALLS?1:2));
                rebuild_map_mesh(&em); char m[96]; snprintf(m, sizeof m, "批量修改 %d 个方块", n); ed_ui_toast(&ui, m);
            } else ed_ui_toast(&ui, "请按 [0] 切到第10格选区工具定 Pos1/Pos2");
        } else if (act == ED_ACT_UNDO && ed_ops_undo(&em, &undo) > 0) { rebuild_map_mesh(&em); ed_ui_toast(&ui, "已撤销"); }
        else if (act == ED_ACT_REDO && ed_ops_redo(&em, &undo) > 0) { rebuild_map_mesh(&em); ed_ui_toast(&ui, "已重做"); }
        else if (act == ED_ACT_CLEAR_CUR_MARKERS) {
            if (ui.mode == ED_MODE_SPAWN_T) em.spawn_t_n = 0; else if (ui.mode == ED_MODE_SPAWN_CT) em.spawn_ct_n = 0;
            else if (ui.mode == ED_MODE_SITE_A) em.has_site_a = 0; else if (ui.mode == ED_MODE_SITE_B) em.has_site_b = 0;
            em.dirty = 1; ed_ui_toast(&ui, "已清空当前模式点位");
        } else if (act == ED_ACT_TP_T && em.spawn_t_n > 0) cam_pos = (Vector3){ em.spawn_t[0][0], em.spawn_t[0][1] + 2.5f, em.spawn_t[0][2] };
        else if (act == ED_ACT_TP_CT && em.spawn_ct_n > 0) cam_pos = (Vector3){ em.spawn_ct[0][0], em.spawn_ct[0][1] + 2.5f, em.spawn_ct[0][2] };
        else if (act == ED_ACT_TP_A && em.has_site_a) cam_pos = (Vector3){ em.site_a[0], em.site_a[1] + 3.0f, em.site_a[2] };
        else if (act == ED_ACT_TP_B && em.has_site_b) cam_pos = (Vector3){ em.site_b[0], em.site_b[1] + 3.0f, em.site_b[2] };

        if (shader_shadow_begin((MapTheme)em.theme, 0, cam_pos, 2)) { voxel_map_draw_shadow(); shader_shadow_end(); }
        shader_world_update((MapTheme)em.theme, 0, 2, cam_pos);
        BeginDrawing();
        ClearBackground((Color){ 126, 178, 232, 255 });
        BeginMode3D(cam);
        voxel_map_draw(2);
        if (hit.hit) {
            Vector3 c = { em.ox + (hit.vx + 0.5f) * em.scale, em.oy + (hit.vy + 0.5f) * em.scale, em.oz + (hit.vz + 0.5f) * em.scale };
            DrawCubeWires(c, em.scale * 1.02f, em.scale * 1.02f, em.scale * 1.02f, WHITE);
            if (ui.mode == ED_MODE_BLOCK) {
                Vector3 p = { em.ox + (hit.vx + hit.nx + 0.5f) * em.scale, em.oy + (hit.vy + hit.ny + 0.5f) * em.scale, em.oz + (hit.vz + hit.nz + 0.5f) * em.scale };
                DrawCubeWires(p, em.scale, em.scale, em.scale, (Color){ 120, 240, 140, 200 });
            }
        }
        if (ui.has_pos1 && ui.has_pos2) {
            int x0 = ui.pos1[0]<ui.pos2[0]?ui.pos1[0]:ui.pos2[0], x1 = ui.pos1[0]>ui.pos2[0]?ui.pos1[0]:ui.pos2[0];
            int y0 = ui.pos1[1]<ui.pos2[1]?ui.pos1[1]:ui.pos2[1], y1 = ui.pos1[1]>ui.pos2[1]?ui.pos1[1]:ui.pos2[1];
            int z0 = ui.pos1[2]<ui.pos2[2]?ui.pos1[2]:ui.pos2[2], z1 = ui.pos1[2]>ui.pos2[2]?ui.pos1[2]:ui.pos2[2];
            Vector3 bc = { em.ox + ((x0 + x1 + 1) * 0.5f) * em.scale, em.oy + ((y0 + y1 + 1) * 0.5f) * em.scale, em.oz + ((z0 + z1 + 1) * 0.5f) * em.scale };
            DrawCubeWires(bc, (x1 - x0 + 1) * em.scale, (y1 - y0 + 1) * em.scale, (z1 - z0 + 1) * em.scale, (Color){ 255, 224, 76, 255 });
        }
        for (int i = 0; i < em.spawn_t_n; i++) draw_marker_pillar(em.spawn_t[i][0], em.spawn_t[i][1], em.spawn_t[i][2], (Color){ 235, 76, 68, 255 }, 0);
        for (int i = 0; i < em.spawn_ct_n; i++) draw_marker_pillar(em.spawn_ct[i][0], em.spawn_ct[i][1], em.spawn_ct[i][2], (Color){ 72, 156, 245, 255 }, 0);
        if (em.has_site_a) draw_marker_pillar(em.site_a[0], em.site_a[1], em.site_a[2], (Color){ 250, 148, 52, 255 }, 1);
        if (em.has_site_b) draw_marker_pillar(em.site_b[0], em.site_b[1], em.site_b[2], (Color){ 250, 224, 68, 255 }, 1);
        EndMode3D();

        char tag[16];
        for (int i = 0; i < em.spawn_t_n; i++) { snprintf(tag, sizeof tag, "T%d", i + 1); draw_marker_tag(cam, em.spawn_t[i][0], em.spawn_t[i][1] + 2.4f, em.spawn_t[i][2], tag, (Color){ 255, 130, 120, 255 }); }
        for (int i = 0; i < em.spawn_ct_n; i++) { snprintf(tag, sizeof tag, "CT%d", i + 1); draw_marker_tag(cam, em.spawn_ct[i][0], em.spawn_ct[i][1] + 2.4f, em.spawn_ct[i][2], tag, (Color){ 130, 198, 255, 255 }); }
        if (em.has_site_a) draw_marker_tag(cam, em.site_a[0], em.site_a[1] + 3.4f, em.site_a[2], "A 包点", (Color){ 255, 184, 96, 255 });
        if (em.has_site_b) draw_marker_tag(cam, em.site_b[0], em.site_b[1] + 3.4f, em.site_b[2], "B 包点", (Color){ 255, 236, 112, 255 });
        ed_ui_draw(&ui, &em, &undo, cam_pos.x, cam_pos.y, cam_pos.z, &hit);
        EndDrawing();
    }

    ed_undo_clear(&undo); ed_map_free(&em);
    voxel_map_shutdown(); shader_world_shutdown(); ui_core_shutdown(); font_ui_shutdown();
    CloseWindow();
    return 0;
}
