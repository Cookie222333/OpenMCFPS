#include "panorama.h"

#include <math.h>
#include <stdint.h>
#include "raylib.h"
#include "rlgl.h"

// 6 high-detail procedural voxel-cavern faces baked once at startup (zero copyright assets).
static Texture2D faces[6];
static int p_ready = 0;

static float hash2(int x, int y, uint32_t s)
{
    uint32_t h = (uint32_t)(x * 374761393 + y * 668265263) ^ s;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xFFFFu) / 65535.0f;
}

static Color mixc(Color a, Color b, float t)
{
    if (t < 0.0f) t = 0.0f; if (t > 1.0f) t = 1.0f;
    return (Color){
        (unsigned char)(a.r + (b.r - a.r) * t),
        (unsigned char)(a.g + (b.g - a.g) * t),
        (unsigned char)(a.b + (b.b - a.b) * t), 255
    };
}

static Texture2D bake_face(int face)
{
    const int S = 256;
    Image img = GenImageColor(S, S, (Color){ 10, 22, 42, 255 });
    Color zenith  = { 8, 18, 38, 255 }, mid_sky = { 26, 60, 102, 255 };
    Color mist    = { 118, 168, 206, 255 };
    Color aurora1 = { 62, 214, 196, 255 }, aurora2 = { 82, 162, 246, 255 };
    Color ice_hi  = { 214, 238, 254, 255 }, ice_mid = { 92, 152, 206, 255 };
    Color ice_dk  = { 22, 46, 82, 255 };

    for (int y = 0; y < S; y++) {
        float v = (float)y / (float)(S - 1);
        for (int x = 0; x < S; x++) {
            float u = (float)x / (float)(S - 1);
            int bx = x / 4, by = y / 4;
            float n = hash2(bx, by, (uint32_t)face * 131u + 7u);
            Color c;
            if (face == 4) { // Frosty starlit night zenith with subtle aurora glow
                c = mixc(zenith, aurora2, 0.14f + 0.10f * sinf(u * 6.283f + v * 3.14f));
                if (n > 0.968f) c = mixc(c, ice_hi, 0.85f);
            } else if (face == 5) { // Frozen mirror lake & packed snowdrifts
                c = mixc(ice_mid, ice_hi, n * 0.28f + 0.22f);
                if (((bx * 3 + by * 5) % 13) == 0) c = mixc(c, ice_dk, 0.16f);
            } else {
                float ang = ((float)face * 0.25f + u * 0.25f) * 6.28318f;
                float hor = expf(-powf((v - 0.56f) * 3.4f, 2.0f));
                c = mixc(zenith, mid_sky, v < 0.56f ? v / 0.56f : 1.0f);
                c = mixc(c, mist, hor * 0.72f);

                // Flowing polar aurora ribbons high across the cold sky
                float rib_y = 0.24f + 0.08f * sinf(ang * 3.0f) + 0.05f * cosf(ang * 7.0f + 1.1f);
                float rib = expf(-powf((v - rib_y) * 9.0f, 2.0f));
                if (v < 0.50f && rib > 0.03f) {
                    Color ac = mixc(aurora1, aurora2, 0.5f + 0.5f * sinf(ang * 5.0f));
                    c = mixc(c, ac, rib * (0.42f + 0.16f * sinf(ang * 13.0f)));
                }
                // Crisp twinkling stars above aurora
                if (v < 0.34f && n > 0.978f) c = mixc(c, ice_hi, 0.85f);

                // Far glacial peak silhouette & foreground snow-capped voxel ridge
                float far_p = 0.56f - fabsf(sinf(ang * 4.0f + 0.7f)) * 0.18f - 0.05f * cosf(ang * 11.0f);
                float near_p = 0.70f - 0.12f * sinf(ang * 6.0f + 2.0f) - 0.07f * cosf(ang * 14.0f) - hash2(bx, face, 55) * 0.03f;
                if (v > far_p) {
                    float d = (v - far_p) / (1.0f - far_p);
                    Color fc = mixc(ice_mid, ice_dk, d * 0.72f);
                    if (v < far_p + 0.035f) fc = mixc(fc, ice_hi, 0.65f);
                    c = mixc(c, fc, 0.82f);
                }
                if (v > near_p) {
                    float d = (v - near_p) / (1.0f - near_p);
                    c = mixc(ice_hi, ice_dk, d * 0.55f + n * 0.14f);
                    if (v < near_p + 0.045f) c = mixc(c, ice_hi, 0.78f);
                }
            }
            ImageDrawPixel(&img, x, y, c);
        }
    }
    Texture2D t = LoadTextureFromImage(img);
    SetTextureFilter(t, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(t, TEXTURE_WRAP_CLAMP);
    UnloadImage(img);
    return t;
}

void panorama_init(void)
{
    if (p_ready) return;
    for (int i = 0; i < 6; i++) faces[i] = bake_face(i);
    p_ready = 1;
}

void panorama_shutdown(void)
{
    if (!p_ready) return;
    for (int i = 0; i < 6; i++) UnloadTexture(faces[i]);
    p_ready = 0;
}

static void draw_face(Texture2D t, Vector3 p0, Vector3 p1, Vector3 p2, Vector3 p3)
{
    rlSetTexture(t.id);
    rlBegin(RL_QUADS);
    rlColor4ub(255, 255, 255, 255);
    // Counter-clockwise winding facing INWARD toward origin (0,0,0)!
    rlTexCoord2f(0, 0); rlVertex3f(p0.x, p0.y, p0.z);
    rlTexCoord2f(1, 0); rlVertex3f(p3.x, p3.y, p3.z);
    rlTexCoord2f(1, 1); rlVertex3f(p2.x, p2.y, p2.z);
    rlTexCoord2f(0, 1); rlVertex3f(p1.x, p1.y, p1.z);
    rlEnd();
}

void panorama_draw(float time_sec, float fov)
{
    if (!p_ready) return;
    float yaw = time_sec * 0.045f;
    float pitch = sinf(time_sec * 0.12f) * 0.05f - 0.02f;
    Camera3D cam = {
        { 0, 0, 0 },
        { sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch) },
        { 0, 1, 0 }, fov, CAMERA_PERSPECTIVE
    };
    const float R = 18.0f;
    ClearBackground((Color){ 16, 36, 68, 255 });
    rlDisableDepthMask();
    rlDisableBackfaceCulling();
    BeginMode3D(cam);
    draw_face(faces[0], (Vector3){-R, R, R},(Vector3){-R,-R, R},(Vector3){ R,-R, R},(Vector3){ R, R, R});
    draw_face(faces[1], (Vector3){ R, R, R},(Vector3){ R,-R, R},(Vector3){ R,-R,-R},(Vector3){ R, R,-R});
    draw_face(faces[2], (Vector3){ R, R,-R},(Vector3){ R,-R,-R},(Vector3){-R,-R,-R},(Vector3){-R, R,-R});
    draw_face(faces[3], (Vector3){-R, R,-R},(Vector3){-R,-R,-R},(Vector3){-R,-R, R},(Vector3){-R, R, R});
    draw_face(faces[4], (Vector3){-R, R,-R},(Vector3){-R, R, R},(Vector3){ R, R, R},(Vector3){ R, R,-R});
    draw_face(faces[5], (Vector3){-R,-R, R},(Vector3){-R,-R,-R},(Vector3){ R,-R,-R},(Vector3){ R,-R, R});

    rlSetTexture(0);
    for (int i = 0; i < 48; i++) {
        float a = (float)i * 2.3999f;
        float dist = 5.0f + (float)(i % 7) * 1.4f;
        float px = sinf(a) * dist;
        float pz = cosf(a) * dist;
        float py = fmodf(time_sec * (0.25f + (i % 5) * 0.08f) + (float)i * 1.3f, 8.0f) - 4.0f;
        DrawCube((Vector3){ px, -py, pz }, 0.07f, 0.07f, 0.07f, (Color){ 210, 246, 255, 220 });
    }
    EndMode3D();
    rlEnableBackfaceCulling();
    rlEnableDepthMask();
    rlSetTexture(0);
    // Subtle deep-cavern vignette for crisp text readability over bright ice crystals
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){ 6, 16, 30, 82 });
}
