#include "editor_ops.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#define MKDIR_ONE(p) _mkdir(p)
#else
#include <sys/stat.h>
#define MKDIR_ONE(p) mkdir((p), 0755)
#endif

void ed_undo_clear(EdUndoStack *u)
{
    if (!u) return;
    for (int i = 0; i < ED_UNDO_MAX; i++) {
        free(u->steps[i].items);
        u->steps[i].items = NULL;
        u->steps[i].count = 0;
    }
    u->head = u->count = u->redo_n = 0;
}

static void push_step(EdUndoStack *u, EdDelta *items, int cnt)
{
    if (!u || !items || cnt <= 0) { free(items); return; }
    // Discard redo tail when pushing new action
    for (int r = 0; r < u->redo_n; r++) {
        int idx = (u->head + r) % ED_UNDO_MAX;
        free(u->steps[idx].items);
        u->steps[idx].items = NULL;
        u->steps[idx].count = 0;
    }
    u->redo_n = 0;
    free(u->steps[u->head].items);
    u->steps[u->head].items = items;
    u->steps[u->head].count = cnt;
    u->head = (u->head + 1) % ED_UNDO_MAX;
    if (u->count < ED_UNDO_MAX) u->count++;
}

void ed_ops_set_single(EditorMap *em, EdUndoStack *u, int x, int y, int z, uint16_t val)
{
    if (!em || x < 0 || y < 0 || z < 0 || x >= em->sx || y >= em->sy || z >= em->sz) return;
    uint16_t old_v = ed_get(em, x, y, z);
    if (old_v == val) return;
    EdDelta *d = (EdDelta *)malloc(sizeof(EdDelta));
    if (!d) { ed_set(em, x, y, z, val); return; }
    d->x = x; d->y = y; d->z = z; d->old_v = old_v; d->new_v = val;
    ed_set(em, x, y, z, val);
    push_step(u, d, 1);
}

int ed_ops_fill_box(EditorMap *em, EdUndoStack *u, int x0, int y0, int z0,
                    int x1, int y1, int z1, uint16_t val, int mode)
{
    if (!em || !em->loaded) return 0;
    if (x0 > x1) { int t = x0; x0 = x1; x1 = t; }
    if (y0 > y1) { int t = y0; y0 = y1; y1 = t; }
    if (z0 > z1) { int t = z0; z0 = z1; z1 = t; }
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (z0 < 0) z0 = 0;
    if (x1 >= em->sx) x1 = em->sx - 1;
    if (y1 >= em->sy) y1 = em->sy - 1;
    if (z1 >= em->sz) z1 = em->sz - 1;
    if (x0 > x1 || y0 > y1 || z0 > z1) return 0;

    int vol = (x1 - x0 + 1) * (y1 - y0 + 1) * (z1 - z0 + 1);
    if (vol <= 0 || vol > 65536) return 0; // safety guard against accidental giant box
    uint16_t nv = (mode == 2) ? 0 : val;
    EdDelta *d = (EdDelta *)malloc((size_t)vol * sizeof(EdDelta));
    if (!d) return 0;
    int cnt = 0;
    for (int y = y0; y <= y1; y++) {
        for (int z = z0; z <= z1; z++) {
            for (int x = x0; x <= x1; x++) {
                if (mode == 1 && x > x0 && x < x1 && z > z0 && z < z1) continue; // hollow walls
                uint16_t ov = ed_get(em, x, y, z);
                if (ov == nv) continue;
                d[cnt].x = x; d[cnt].y = y; d[cnt].z = z;
                d[cnt].old_v = ov; d[cnt].new_v = nv;
                cnt++;
                ed_set(em, x, y, z, nv);
            }
        }
    }
    if (cnt > 0) push_step(u, d, cnt);
    else free(d);
    return cnt;
}

int ed_ops_undo(EditorMap *em, EdUndoStack *u)
{
    if (!em || !u || u->count <= 0) return 0;
    u->head = (u->head - 1 + ED_UNDO_MAX) % ED_UNDO_MAX;
    u->count--;
    u->redo_n++;
    EdUndoStep *s = &u->steps[u->head];
    for (int i = s->count - 1; i >= 0; i--)
        ed_set(em, s->items[i].x, s->items[i].y, s->items[i].z, s->items[i].old_v);
    return s->count;
}

int ed_ops_redo(EditorMap *em, EdUndoStack *u)
{
    if (!em || !u || u->redo_n <= 0) return 0;
    EdUndoStep *s = &u->steps[u->head];
    for (int i = 0; i < s->count; i++)
        ed_set(em, s->items[i].x, s->items[i].y, s->items[i].z, s->items[i].new_v);
    u->head = (u->head + 1) % ED_UNDO_MAX;
    u->count++;
    u->redo_n--;
    return s->count;
}

int ed_ops_remove_nearest_spawn(float arr[][3], int *cnt, float wx, float wy, float wz, float max_r)
{
    if (!arr || !cnt || *cnt <= 0) return 0;
    int best = -1;
    float best_d2 = max_r * max_r;
    for (int i = 0; i < *cnt; i++) {
        float dx = arr[i][0] - wx, dy = arr[i][1] - wy, dz = arr[i][2] - wz;
        float d2 = dx * dx + dy * dy + dz * dz;
        if (d2 < best_d2) { best_d2 = d2; best = i; }
    }
    if (best < 0) return 0;
    for (int i = best; i < *cnt - 1; i++) {
        arr[i][0] = arr[i + 1][0]; arr[i][1] = arr[i + 1][1]; arr[i][2] = arr[i + 1][2];
    }
    (*cnt)--;
    return 1;
}

static int write_tactical_json(const EditorMap *em, const char *path)
{
    FILE *fp = fopen(path, "w");
    if (!fp) return 0;
    fprintf(fp, "{\n  \"map\": \"%s\",\n  \"size\": [%d, %d, %d],\n  \"scale\": %.4f,\n",
            em->code, em->sx, em->sy, em->sz, em->scale);
    fprintf(fp, "  \"site_a\": %s", em->has_site_a ? "[" : "null,\n");
    if (em->has_site_a) fprintf(fp, "%.2f, %.2f, %.2f],\n", em->site_a[0], em->site_a[1], em->site_a[2]);
    fprintf(fp, "  \"site_b\": %s", em->has_site_b ? "[" : "null,\n");
    if (em->has_site_b) fprintf(fp, "%.2f, %.2f, %.2f],\n", em->site_b[0], em->site_b[1], em->site_b[2]);
    fprintf(fp, "  \"spawn_t\": [");
    for (int i = 0; i < em->spawn_t_n; i++)
        fprintf(fp, "%s[%.2f, %.2f, %.2f]", i ? ", " : "", em->spawn_t[i][0], em->spawn_t[i][1], em->spawn_t[i][2]);
    fprintf(fp, "],\n  \"spawn_ct\": [");
    for (int i = 0; i < em->spawn_ct_n; i++)
        fprintf(fp, "%s[%.2f, %.2f, %.2f]", i ? ", " : "", em->spawn_ct[i][0], em->spawn_ct[i][1], em->spawn_ct[i][2]);
    fprintf(fp, "]\n}\n");
    fclose(fp);
    return 1;
}

int ed_map_export(EditorMap *em, char *out_dir, int cap)
{
    if (!em || !em->loaded) return 0;
    ed_map_save(em);
    MKDIR_ONE("exports");
    char dir[192];
    snprintf(dir, sizeof dir, "exports/%s", em->code);
    MKDIR_ONE(dir);
    char p1[240], p2[240], p3[240];
    snprintf(p1, sizeof p1, "%s/%s.omcv", dir, em->code);
    snprintf(p2, sizeof p2, "%s/%s.txt", dir, em->code);
    snprintf(p3, sizeof p3, "%s/%s_tactical.json", dir, em->code);
    int ok = ed_write_pair(em, p1, p2) && write_tactical_json(em, p3);
    if (ok && out_dir && cap > 0) snprintf(out_dir, (size_t)cap, "%s", dir);
    return ok;
}
