// Quality-scaled procedural architectural textures: Low=128x128, Med=256x256, High=512x512.
#ifndef TEXTURES_H
#define TEXTURES_H

#include "raylib.h"
#include "map.h"

typedef enum {
    TEX_FLOOR = 0,
    TEX_WALL,
    TEX_CRATE,
    TEX_PILLAR,
    TEX_STEP,
    TEX_WOOD,
    TEX_TRIM,
    TEX_CONCRETE,
    TEX_COUNT
} TexId;

void      textures_init(int quality);
void      textures_set_quality(int quality);
int       textures_resolution(void);
int       textures_generation(void);
void      textures_shutdown(void);
Texture2D textures_get(MapTheme theme, TexId id);
Color     theme_sky_color(MapTheme theme);

#endif
