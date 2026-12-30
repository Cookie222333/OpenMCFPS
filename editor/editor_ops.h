// Undo/Redo delta stack, WorldEdit box fill/walls/clear, and tactical marker hit-removal.
#ifndef EDITOR_OPS_H
#define EDITOR_OPS_H

#include "editor_io.h"
#include <stdint.h>

#define ED_UNDO_MAX 32

typedef struct {
    int      x, y, z;
    uint16_t old_v, new_v;
} EdDelta;

typedef struct {
    EdDelta *items;
    int      count;
} EdUndoStep;

typedef struct {
    EdUndoStep steps[ED_UNDO_MAX];
    int        head;  // next write index
    int        count; // valid undo steps
    int        redo_n;
} EdUndoStack;

void ed_undo_clear(EdUndoStack *u);
void ed_ops_set_single(EditorMap *em, EdUndoStack *u, int x, int y, int z, uint16_t val);
int  ed_ops_fill_box(EditorMap *em, EdUndoStack *u, int x0, int y0, int z0,
                     int x1, int y1, int z1, uint16_t val, int mode); // 0=solid, 1=walls, 2=clear
int  ed_ops_undo(EditorMap *em, EdUndoStack *u);
int  ed_ops_redo(EditorMap *em, EdUndoStack *u);
int  ed_ops_remove_nearest_spawn(float arr[][3], int *cnt, float wx, float wy, float wz, float max_r);

#endif
