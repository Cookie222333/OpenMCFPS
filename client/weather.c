#include "weather.h"
#include "rlgl.h"
#include <math.h>
#include <string.h>

static float clp(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static float lrp(float a, float b, float t) { return a + (b - a) * t; }
static uint32_t whash(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; return x ^ (x >> 16); }

static Color lerp_col(Color a, Color b, float t)
{
    t = clp(t, 0.0f, 1.0f);
    return (Color){
        (unsigned char)lrp(a.r, b.r, t), (unsigned char)lrp(a.g, b.g, t),
        (unsigned char)lrp(a.b, b.b, t), (unsigned char)lrp(a.a, b.a, t)
    };
}

const char *weather_name(int mode)
{
    static const char *WN[WEATHER_COUNT] = {
        "晴朗日照", "动态昼夜", "金色黄昏", "阴雨湿滑", "雷暴闪电", "极光雪夜"
    };
    return WN[(mode >= 0 && mode < WEATHER_COUNT) ? mode : 0];
}

void weather_eval(MapTheme theme, int mode, float t, WeatherState *ws)
{
    memset(ws, 0, sizeof *ws);
    ws->fog_scale = 1.0f;
    ws->sun_dir = (Vector3){ 0.46f, 0.78f, 0.42f };
    ws->sun_col[0] = 1.46f; ws->sun_col[1] = 1.34f; ws->sun_col[2] = 1.12f;
    ws->sky_col[0] = 0.82f; ws->sky_col[1] = 0.98f; ws->sky_col[2] = 1.22f;
    ws->gnd_col[0] = 0.62f; ws->gnd_col[1] = 0.54f; ws->gnd_col[2] = 0.44f;
    ws->fog_col[0] = 0.86f; ws->fog_col[1] = 0.86f; ws->fog_col[2] = 0.82f;
    ws->sky_top = (Color){ 44, 118, 214, 255 };
    ws->sky_mid = (Color){ 152, 202, 242, 255 };
    ws->sky_hor = (Color){ 232, 222, 200, 255 };
    ws->disc_col = (Color){ 255, 252, 232, 255 };
    ws->halo_col = (Color){ 255, 232, 168, 105 };

    if (mode == WEATHER_CLEAR && theme == THEME_ARENA) {
        ws->sun_col[0] = 1.05f; ws->sun_col[1] = 1.05f; ws->sun_col[2] = 1.02f;
        ws->fog_col[0] = 0.72f; ws->fog_col[1] = 0.78f; ws->fog_col[2] = 0.88f;
    } else if (mode == WEATHER_CYCLE) {
        // Real 60-second solar/lunar orbit across sky dome!
        float ang = fmodf(t * 0.105f + 0.55f, 6.2831853f);
        float elev = sinf(ang);
        float sx = cosf(ang) * 0.88f, sz = 0.38f;
        float day = clp(elev * 2.4f + 0.25f, 0.0f, 1.0f);
        float dusk = clp(1.0f - fabsf(elev) * 3.2f, 0.0f, 1.0f);
        ws->night = 1.0f - day;
        if (elev >= -0.04f) {
            float y = elev < 0.14f ? 0.14f : elev;
            float inv = 1.0f / sqrtf(sx * sx + y * y + sz * sz);
            ws->sun_dir = (Vector3){ sx * inv, y * inv, sz * inv };
        } else {
            float y = -elev < 0.18f ? 0.18f : -elev;
            float inv = 1.0f / sqrtf(sx * sx + y * y + sz * sz);
            ws->sun_dir = (Vector3){ -sx * inv, y * inv, -sz * inv };
        }
        ws->sun_col[0] = lrp(0.54f, 1.24f, day) + dusk * 0.32f;
        ws->sun_col[1] = lrp(0.66f, 1.06f, day) - dusk * 0.16f;
        ws->sun_col[2] = lrp(0.96f, 0.86f, day) - dusk * 0.34f;
        ws->sky_col[0] = lrp(0.24f, 0.64f, day) + dusk * 0.22f;
        ws->sky_col[1] = lrp(0.32f, 0.82f, day) - dusk * 0.10f;
        ws->sky_col[2] = lrp(0.56f, 1.05f, day) - dusk * 0.22f;
        ws->gnd_col[0] = lrp(0.18f, 0.44f, day) + dusk * 0.12f;
        ws->gnd_col[1] = lrp(0.20f, 0.38f, day);
        ws->gnd_col[2] = lrp(0.28f, 0.30f, day);
        ws->fog_col[0] = lrp(0.14f, 0.84f, day) + dusk * 0.26f;
        ws->fog_col[1] = lrp(0.18f, 0.78f, day) - dusk * 0.08f;
        ws->fog_col[2] = lrp(0.28f, 0.70f, day) - dusk * 0.20f;
        ws->sky_top = lerp_col((Color){ 10, 16, 36, 255 }, (Color){ 44, 118, 214, 255 }, day);
        ws->sky_mid = lerp_col((Color){ 24, 34, 62, 255 }, (Color){ 152, 202, 242, 255 }, day);
        ws->sky_hor = lerp_col(lerp_col((Color){ 32, 42, 72, 255 }, (Color){ 232, 220, 198, 255 }, day),
                               (Color){ 248, 146, 78, 255 }, dusk * 0.85f);
        ws->disc_col = lerp_col((Color){ 224, 236, 255, 255 }, (Color){ 255, 238, 188, 255 }, day);
        ws->halo_col = lerp_col((Color){ 126, 158, 228, 70 }, (Color){ 255, 168, 92, 115 }, day * 0.6f + dusk * 0.4f);
    } else if (mode == WEATHER_SUNSET) {
        ws->sun_dir = (Vector3){ -0.82f, 0.28f, 0.50f };
        ws->sun_col[0] = 1.42f; ws->sun_col[1] = 0.78f; ws->sun_col[2] = 0.42f;
        ws->sky_col[0] = 0.82f; ws->sky_col[1] = 0.56f; ws->sky_col[2] = 0.68f;
        ws->gnd_col[0] = 0.46f; ws->gnd_col[1] = 0.30f; ws->gnd_col[2] = 0.24f;
        ws->fog_col[0] = 0.90f; ws->fog_col[1] = 0.56f; ws->fog_col[2] = 0.42f;
        ws->sky_top = (Color){ 38, 42, 92, 255 }; ws->sky_mid = (Color){ 198, 98, 86, 255 };
        ws->sky_hor = (Color){ 252, 162, 92, 255 }; ws->disc_col = (Color){ 255, 218, 134, 255 };
        ws->halo_col = (Color){ 255, 126, 62, 128 };
    } else if (mode == WEATHER_RAIN || mode == WEATHER_STORM) {
        int st = (mode == WEATHER_STORM);
        ws->rain = st ? 1.0f : 0.72f;
        ws->wetness = st ? 1.0f : 0.86f;
        ws->fog_scale = st ? 0.55f : 0.72f;
        ws->sun_dir = (Vector3){ 0.35f, 0.84f, -0.42f };
        // Real periodic lightning bolts during thunder storm!
        if (st) {
            float cyc = fmodf(t, 6.4f);
            if (cyc > 5.75f && cyc < 5.95f) ws->flash = sinf((cyc - 5.75f) / 0.20f * 3.14159f);
            else if (cyc > 6.02f && cyc < 6.14f) ws->flash = sinf((cyc - 6.02f) / 0.12f * 3.14159f) * 0.75f;
        }
        float fl = ws->flash;
        ws->sun_col[0] = (st ? 0.56f : 0.82f) + fl * 1.45f;
        ws->sun_col[1] = (st ? 0.62f : 0.88f) + fl * 1.52f;
        ws->sun_col[2] = (st ? 0.74f : 1.00f) + fl * 1.75f;
        ws->sky_col[0] = (st ? 0.48f : 0.66f) + fl * 0.85f;
        ws->sky_col[1] = (st ? 0.54f : 0.74f) + fl * 0.92f;
        ws->sky_col[2] = (st ? 0.66f : 0.88f) + fl * 1.05f;
        ws->gnd_col[0] = 0.38f + fl * 0.30f; ws->gnd_col[1] = 0.42f + fl * 0.32f; ws->gnd_col[2] = 0.48f + fl * 0.38f;
        ws->fog_col[0] = (st ? 0.38f : 0.56f) + fl * 0.55f;
        ws->fog_col[1] = (st ? 0.43f : 0.62f) + fl * 0.60f;
        ws->fog_col[2] = (st ? 0.52f : 0.72f) + fl * 0.68f;
        ws->sky_top = lerp_col(st ? (Color){ 24, 30, 44, 255 } : (Color){ 56, 68, 86, 255 }, WHITE, fl * 0.65f);
        ws->sky_mid = lerp_col(st ? (Color){ 46, 54, 70, 255 } : (Color){ 96, 108, 126, 255 }, WHITE, fl * 0.72f);
        ws->sky_hor = lerp_col(st ? (Color){ 68, 78, 96, 255 } : (Color){ 126, 138, 152, 255 }, WHITE, fl * 0.65f);
        ws->disc_col = (Color){ 180, 195, 214, 90 }; ws->halo_col = (Color){ 160, 178, 200, 40 };
    } else if (mode == WEATHER_SNOW) {
        ws->snow = 0.92f; ws->night = 0.88f; ws->wetness = 0.22f; ws->fog_scale = 0.78f;
        ws->sun_dir = (Vector3){ 0.40f, 0.68f, -0.61f };
        ws->sun_col[0] = 0.62f; ws->sun_col[1] = 0.78f; ws->sun_col[2] = 1.08f;
        ws->sky_col[0] = 0.32f; ws->sky_col[1] = 0.52f; ws->sky_col[2] = 0.76f;
        ws->gnd_col[0] = 0.24f; ws->gnd_col[1] = 0.32f; ws->gnd_col[2] = 0.44f;
        ws->fog_col[0] = 0.16f; ws->fog_col[1] = 0.24f; ws->fog_col[2] = 0.38f;
        ws->sky_top = (Color){ 10, 18, 42, 255 }; ws->sky_mid = (Color){ 24, 52, 86, 255 };
        ws->sky_hor = (Color){ 46, 78, 114, 255 }; ws->disc_col = (Color){ 232, 242, 255, 255 };
        ws->halo_col = (Color){ 116, 224, 198, 86 };
    }
    float ln = sqrtf(ws->sun_dir.x * ws->sun_dir.x + ws->sun_dir.y * ws->sun_dir.y + ws->sun_dir.z * ws->sun_dir.z);
    if (ln > 1e-4f) { ws->sun_dir.x /= ln; ws->sun_dir.y /= ln; ws->sun_dir.z /= ln; }
}

void weather_draw_sky(const WeatherState *ws, Vector3 cam_pos, float t)
{
    float R = 260.0f;
    rlDisableDepthMask(); rlDisableBackfaceCulling();
    rlBegin(RL_QUADS);
    for (int i = 0; i < 24; i++) {
        float a0 = (float)i / 24.0f * 6.2831853f, a1 = (float)(i + 1) / 24.0f * 6.2831853f;
        float x0 = cam_pos.x + cosf(a0) * R, z0 = cam_pos.z + sinf(a0) * R;
        float x1 = cam_pos.x + cosf(a1) * R, z1 = cam_pos.z + sinf(a1) * R;
        rlColor4ub(ws->sky_hor.r, ws->sky_hor.g, ws->sky_hor.b, 255); rlVertex3f(x0, cam_pos.y - 36.0f, z0);
        rlColor4ub(ws->sky_hor.r, ws->sky_hor.g, ws->sky_hor.b, 255); rlVertex3f(x1, cam_pos.y - 36.0f, z1);
        rlColor4ub(ws->sky_mid.r, ws->sky_mid.g, ws->sky_mid.b, 255); rlVertex3f(x1, cam_pos.y + 56.0f, z1);
        rlColor4ub(ws->sky_mid.r, ws->sky_mid.g, ws->sky_mid.b, 255); rlVertex3f(x0, cam_pos.y + 56.0f, z0);
        rlColor4ub(ws->sky_mid.r, ws->sky_mid.g, ws->sky_mid.b, 255); rlVertex3f(x0, cam_pos.y + 56.0f, z0);
        rlColor4ub(ws->sky_mid.r, ws->sky_mid.g, ws->sky_mid.b, 255); rlVertex3f(x1, cam_pos.y + 56.0f, z1);
        rlColor4ub(ws->sky_top.r, ws->sky_top.g, ws->sky_top.b, 255); rlVertex3f(cam_pos.x, cam_pos.y + 185.0f, cam_pos.z);
        rlColor4ub(ws->sky_top.r, ws->sky_top.g, ws->sky_top.b, 255); rlVertex3f(cam_pos.x, cam_pos.y + 185.0f, cam_pos.z);
    }
    rlEnd();

    // Volumetric MC blocky drifting cloud layer
    unsigned char ca = (unsigned char)(ws->rain > 0.2f ? 195 : (ws->night > 0.5f ? 80 : 165));
    Color ccol = ws->rain > 0.2f ? (Color){ 96, 106, 122, ca } : (ws->night > 0.5f ? (Color){ 72, 92, 124, ca } : (Color){ 246, 248, 252, ca });
    for (int i = 0; i < 18; i++) {
        uint32_t h = whash((uint32_t)(i * 131 + 17));
        float cx = cam_pos.x + fmodf((float)(h & 255) * 1.4f + t * 2.4f, 340.0f) - 170.0f;
        float cz = cam_pos.z + (float)((h >> 8) & 255) * 1.3f - 165.0f;
        float cw = 18.0f + (float)((h >> 16) & 15) * 2.2f, cd = 12.0f + (float)((h >> 20) & 15) * 1.6f;
        DrawCube((Vector3){ cx, cam_pos.y + 72.0f + (float)(i % 3) * 4.0f, cz }, cw, 3.2f, cd, ccol);
    }

    // Aurora curtains & starfield at night/snow
    if (ws->night > 0.35f) {
        unsigned char sa = (unsigned char)(ws->night * 220.0f);
        for (int i = 0; i < 64; i++) {
            uint32_t h = whash((uint32_t)(i * 977 + 3));
            float a = (float)(h & 1023) / 1024.0f * 6.2831853f;
            float e = 0.25f + (float)((h >> 10) & 255) / 255.0f * 0.70f;
            float rr = 215.0f;
            Vector3 sp = { cam_pos.x + cosf(a) * cosf(e) * rr, cam_pos.y + sinf(e) * rr, cam_pos.z + sinf(a) * cosf(e) * rr };
            DrawCube(sp, 1.4f, 1.4f, 1.4f, (Color){ 232, 240, 255, sa });
        }
        if (ws->snow > 0.2f) {
            for (int i = 0; i < 14; i++) {
                float u = (float)i / 14.0f, ang = u * 3.2f - 1.6f + sinf(t * 0.25f + u * 4.0f) * 0.12f;
                Vector3 p = { cam_pos.x + cosf(ang) * 175.0f, cam_pos.y + 84.0f + sinf(t * 0.9f + u * 6.0f) * 8.0f, cam_pos.z + sinf(ang) * 175.0f };
                DrawCube(p, 26.0f, 32.0f, 2.5f, (Color){ (unsigned char)(54 + i * 6), 232, (unsigned char)(176 + i * 4), 52 });
            }
        }
    }

    // Sun / Moon disc & halo
    if (ws->rain < 0.4f) {
        Vector3 sp = { cam_pos.x + ws->sun_dir.x * 205.0f, cam_pos.y + ws->sun_dir.y * 205.0f, cam_pos.z + ws->sun_dir.z * 205.0f };
        DrawSphere(sp, 18.0f, ws->halo_col);
        DrawCube(sp, 14.0f, 14.0f, 14.0f, ws->disc_col); // iconic crisp MC square sun/moon!
    }
    rlEnableBackfaceCulling(); rlEnableDepthMask();
}

void weather_draw_precip(const WeatherState *ws, Vector3 cam_pos, float t)
{
    if (ws->rain > 0.05f) {
        int cnt = (int)(260.0f + ws->rain * 180.0f);
        Color rc = { 188, 212, 238, (unsigned char)(115 + ws->rain * 75) };
        rlBegin(RL_LINES);
        rlColor4ub(rc.r, rc.g, rc.b, rc.a);
        for (int i = 0; i < cnt; i++) {
            uint32_t h = whash((uint32_t)(i * 733 + 19));
            float rx = ((float)(h & 1023) / 1024.0f - 0.5f) * 34.0f;
            float rz = ((float)((h >> 10) & 1023) / 1024.0f - 0.5f) * 34.0f;
            float ph = fmodf(((float)((h >> 20) & 1023) / 1024.0f) * 24.0f - t * 26.0f, 24.0f);
            if (ph < 0.0f) ph += 24.0f;
            float x = cam_pos.x + rx, y = cam_pos.y - 6.0f + ph, z = cam_pos.z + rz;
            rlVertex3f(x, y, z);
            rlVertex3f(x + 0.14f, y - 0.95f, z + 0.08f);
        }
        rlEnd();
    }
    if (ws->snow > 0.05f) {
        int cnt = 260;
        Color sc = { 238, 246, 255, 225 };
        for (int i = 0; i < cnt; i++) {
            uint32_t h = whash((uint32_t)(i * 911 + 5));
            float bx = ((float)(h & 1023) / 1024.0f - 0.5f) * 36.0f;
            float bz = ((float)((h >> 10) & 1023) / 1024.0f - 0.5f) * 36.0f;
            float ph = fmodf(((float)((h >> 20) & 1023) / 1024.0f) * 22.0f - t * 2.4f, 22.0f);
            if (ph < 0.0f) ph += 22.0f;
            float x = cam_pos.x + bx + sinf(t * 1.4f + i) * 0.65f;
            float y = cam_pos.y - 5.0f + ph;
            float z = cam_pos.z + bz + cosf(t * 1.2f + i * 0.7f) * 0.65f;
            DrawCube((Vector3){ x, y, z }, 0.09f, 0.09f, 0.09f, sc);
        }
    }
}
