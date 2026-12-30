// CozyUI+ Developer Map Editor HUD, 10-slot hotbar (slot 10 = Selection Wand), ESC menu & hotkey panel.
#ifndef EDITOR_UI_H
#define EDITOR_UI_H

#include "editor_io.h"
#include "editor_ops.h"

enum {
    ED_MODE_BLOCK    = 0,
    ED_MODE_SELECT   = 1,
    ED_MODE_SPAWN_T  = 2,
    ED_MODE_SPAWN_CT = 3,
    ED_MODE_SITE_A   = 4,
    ED_MODE_SITE_B   = 5
};

enum {
    ED_ACT_NONE = 0,
    ED_ACT_PROJECT_HUB,
    ED_ACT_LOAD_JAR,
    ED_ACT_SAVE,
    ED_ACT_EXPORT,
    ED_ACT_FILL_SOLID,
    ED_ACT_FILL_WALLS,
    ED_ACT_FILL_CLEAR,
    ED_ACT_UNDO,
    ED_ACT_REDO,
    ED_ACT_CLEAR_CUR_MARKERS,
    ED_ACT_TP_T,
    ED_ACT_TP_CT,
    ED_ACT_TP_A,
    ED_ACT_TP_B,
    ED_ACT_RESUME,
    ED_ACT_SAVE_QUIT,
    ED_ACT_QUIT
};

typedef struct {
    int   mode;
    int   hotbar[9];      // slots 0..8 = MC blocks; slot 9 ([0]) = Selection Wand Tool!
    int   hotbar_slot;    // 0..9 (9 = Selection Tool)
    int   sel_mat;        // active block ID (1..mc_jar_block_count-1)
    int   sel_shape;      // 0..VSHAPE_COUNT-1
    int   cursor_mode;    // 0=flying FPS look, 1=UI browser
    int   pause_menu;     // ESC pause / exit confirmation dialog
    int   show_help;      // [F1] full shortcut reference overlay
    int   cat_filter;
    int   page;
    char  search[48];
    int   search_focus;
    int   has_pos1, has_pos2;
    int   pos1[3], pos2[3];
    int   action;         // ED_ACT_*
    float toast_t;
    char  toast_msg[128];
} EditorUiState;

const char *ed_shape_name(int shape);
void ed_ui_init(EditorUiState *ui);
void ed_ui_select_slot(EditorUiState *ui, int slot); // 0..8 block, 9=Selection Wand
void ed_ui_toast(EditorUiState *ui, const char *msg);
void ed_ui_handle_text_input(EditorUiState *ui);
void ed_ui_draw(EditorUiState *ui, const EditorMap *em, const EdUndoStack *undo,
                float cx, float cy, float cz, const EdRayHit *hit);

#endif
