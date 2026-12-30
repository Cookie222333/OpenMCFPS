// CozyUI+ Project Hub for Developer Map Editor (Create New Project + Recent Projects History; zero bundled maps).
#ifndef EDITOR_PROJ_H
#define EDITOR_PROJ_H

#define ED_PROJ_MAX 16

typedef struct {
    char code[32];
    char omcv_path[256];
    int  sx, sy, sz, theme;
} EdProjectItem;

typedef struct {
    EdProjectItem items[ED_PROJ_MAX];
    int           count;
    char          new_name[32];
    int           name_focus;
    int           size_preset; // 0=48x24x48, 1=64x28x64, 2=96x32x96
    int           theme_idx;   // 0..3
    int           open_req;    // -1=none, >=0 index in items
    int           create_req;
    int           import_req;
    int           quit_req;
} EdProjectHub;

void ed_proj_init(EdProjectHub *h);
void ed_proj_record(EdProjectHub *h, const char *code, const char *omcv_path, int sx, int sy, int sz, int theme);
void ed_proj_draw(EdProjectHub *h);

#endif
