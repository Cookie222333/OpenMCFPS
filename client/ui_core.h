// Responsive OpenMCFPS CozyUI+ nine-slice UI toolkit (zero-offset display_mouse + DPI-safe scaling).
#ifndef UI_CORE_H
#define UI_CORE_H

#include "raylib.h"

void  ui_core_init(void);
void  ui_core_begin_frame(void);
void  ui_core_shutdown(void);

float ui_s(float v);               // scale virtual 1080p units -> current window pixels
int   ui_fs(int base_1080_px);     // scale font size gracefully with readable floor

void ui_panel(Rectangle r);
void ui_panel_titled(Rectangle r, const char *title, Color accent);
void ui_pill(Rectangle r, Color tint);
void ui_slot(Rectangle r, int active, Color accent);
int  ui_button(Rectangle r, const char *label, Color accent);
int  ui_tab(Rectangle r, const char *label, int active);
int  ui_slider(Rectangle r, const char *label, float *val, float lo, float hi, const char *fmt);
void ui_stat_bar(Rectangle r, const char *label, float ratio01, const char *val_txt, Color fill);
void ui_text_field(Rectangle r, const char *label, char *buf, int cap, int field_id,
                   int *active_field, int digits_only);
void ui_brand_logo(int cx, int y, float time_sec);

#endif
