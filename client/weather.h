// Real-time MC dynamic day/night cycle, sun/moon orbit, lightning storms, 3D rain & snow particles.
#ifndef WEATHER_H
#define WEATHER_H

#include "raylib.h"
#include "map.h"

enum {
    WEATHER_CLEAR   = 0, // Bright sun + sharp raytraced shadows + clouds
    WEATHER_CYCLE   = 1, // Real moving sun/moon day-night cycle
    WEATHER_SUNSET  = 2, // Low golden dusk + long dramatic shadows
    WEATHER_RAIN    = 3, // Overcast rain + 3D raindrops + wet puddle raytraced reflections
    WEATHER_STORM   = 4, // Heavy storm + real sky/lighting lightning flashes
    WEATHER_SNOW    = 5, // Aurora snowy night + moonlight shadows + 3D falling snow
    WEATHER_COUNT   = 6
};

typedef struct {
    Vector3 sun_dir;
    float   sun_col[3];
    float   sky_col[3];
    float   gnd_col[3];
    float   fog_col[3];
    Color   sky_top, sky_mid, sky_hor, disc_col, halo_col;
    float   rain;      // 0..1
    float   snow;      // 0..1
    float   wetness;   // 0..1 (puddles + wet specular + RT reflections)
    float   flash;     // 0..1 (lightning bolt illumination)
    float   night;     // 0..1 (stars + aurora + emissive glow boost)
    float   fog_scale; // multiplier for fog distance
} WeatherState;

void weather_eval(MapTheme theme, int mode, float time_sec, WeatherState *ws);
void weather_draw_sky(const WeatherState *ws, Vector3 cam_pos, float time_sec);
void weather_draw_precip(const WeatherState *ws, Vector3 cam_pos, float time_sec);
const char *weather_name(int mode);

#endif
