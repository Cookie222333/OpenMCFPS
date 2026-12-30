// Real-time GLSL 330 animated liquid water shader (3-wave ripples, Fresnel sky reflection, sun glint, caustics).
#ifndef SHADER_WATER_H
#define SHADER_WATER_H

#include "raylib.h"
#include "weather.h"

void   shader_water_init(void);
void   shader_water_shutdown(void);
Shader shader_water_get(void);
void   shader_water_update(const WeatherState *ws, Vector3 cam_pos, float time_sec, float fog_dist, float quality);

#endif
