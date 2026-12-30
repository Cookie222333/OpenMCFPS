// OpenGL 3.3 Real Hardware 2048x2048 Shadow Map MC Shaders (BSL-style soft PCF shadows, clean GI & dynamic weather).
#ifndef SHADER_WORLD_H
#define SHADER_WORLD_H

#include "raylib.h"
#include "map.h"

void      shader_world_init(void);
void      shader_world_shutdown(void);
Shader    shader_world_get(void);
Shader    shader_gun_get(void);
Texture2D shader_world_shadow_tex(void);
int       shader_shadow_begin(MapTheme theme, int sky_style, Vector3 focus_pos, int quality);
void      shader_shadow_end(void);
void      shader_world_set_shadow_cfg(float strength, float size);
void      shader_world_update(MapTheme theme, int sky_style, int quality, Vector3 cam_pos);
void      shader_world_draw_sky(MapTheme theme, int sky_style, Vector3 cam_pos);
void      shader_world_draw_weather(MapTheme theme, int sky_style, Vector3 cam_pos);

#endif
