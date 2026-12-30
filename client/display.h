// Crisp native-resolution display manager: borderless fullscreen + zero-offset mouse mapping.
#ifndef DISPLAY_H
#define DISPLAY_H

#include "raylib.h"

void    display_init(int start_fullscreen, const char *title);
void    display_set_fullscreen(int fullscreen);
int     display_is_fullscreen(void);
void    display_toggle_fullscreen(void);
void    display_begin_frame(void);
void    display_set_gameplay_ime(int in_gameplay);

// Logical screen dimensions and responsive UI scale factor (relative to 1080p baseline)
int     display_w(void);
int     display_h(void);
float   display_ui_scale(void);
Vector2 display_mouse(void);

#endif
