// Crisp high-resolution anti-aliased Chinese + English UI font renderer (OpenMCFPS).
#ifndef FONT_UI_H
#define FONT_UI_H

#include "raylib.h"

void font_ui_init(void);
void font_ui_shutdown(void);
void ui_text(const char *text, int x, int y, int size, Color color);
void ui_text_shadow(const char *text, int x, int y, int size, Color color);
int  ui_measure(const char *text, int size);

#endif
