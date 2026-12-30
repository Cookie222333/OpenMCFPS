// Mutable OMCV/OMC3 voxel map + tactical markers (AB sites, T/CT spawns) & export engine.
#ifndef EDITOR_IO_H
#define EDITOR_IO_H

#include <stdint.h>

#define ED_MAX_SPAWNS 16

typedef struct {
    int       loaded;
    char      code[32];
    int       theme;
    int       sx, sy, sz;
    float     ox, oy, oz, scale;
    uint16_t *data;
    float     spawn_t[ED_MAX_SPAWNS][3];
    int       spawn_t_n;
    float     spawn_ct[ED_MAX_SPAWNS][3];
    int       spawn_ct_n;
    float     site_a[3];
    int       has_site_a;
    float     site_b[3];
    int       has_site_b;
    int       dirty;
} EditorMap;

typedef struct {
    int   hit;
    int   vx, vy, vz;
    int   nx, ny, nz;
    float dist;
} EdRayHit;

int      ed_map_load(EditorMap *em, const char *code);
int      ed_map_load_path(EditorMap *em, const char *omcv_path);
void     ed_map_create_flat(EditorMap *em, const char *code, int sx, int sy, int sz);
void     ed_map_free(EditorMap *em);
int      ed_map_save(EditorMap *em);
int      ed_write_pair(const EditorMap *em, const char *omcv_path, const char *txt_path);
int      ed_map_export(EditorMap *em, char *out_dir, int cap);
uint16_t ed_get(const EditorMap *em, int x, int y, int z);
void     ed_set(EditorMap *em, int x, int y, int z, uint16_t val);
EdRayHit ed_raycast(const EditorMap *em, float ox, float oy, float oz,
                    float dx, float dy, float dz, float max_dist);

#endif
