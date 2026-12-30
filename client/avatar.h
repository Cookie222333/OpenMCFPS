// Player avatar manager: custom local image (PNG/JPG/BMP) OR sharp MC skin face+hat crop + tactical frames.
#ifndef AVATAR_H
#define AVATAR_H

#include "raylib.h"

void avatar_init(void);
void avatar_shutdown(void);
int  avatar_load_custom(const char *path);
void avatar_clear_custom(void);
int  avatar_has_custom(void);
void avatar_draw(const char *mc_name, int is_local, int frame_style, Rectangle dst, int dead);

#endif
