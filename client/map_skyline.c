#include "map_skyline.h"

#include <math.h>
#include "raylib.h"

static void draw_voxel_dome(float cx, float y, float cz, float rad, Color c_main, Color c_tip)
{
    int layers = 5;
    for (int i = 0; i < layers; i++) {
        float t = (float)i / (float)layers;
        float w = rad * 2.0f * cosf(t * 1.25f);
        float h = rad * 0.34f;
        Color col = {
            (unsigned char)(c_main.r + (c_tip.r - c_main.r) * t),
            (unsigned char)(c_main.g + (c_tip.g - c_main.g) * t),
            (unsigned char)(c_main.b + (c_tip.b - c_main.b) * t), 255
        };
        DrawCube((Vector3){ cx, y + i * h + h * 0.5f, cz }, w, h + 0.08f, w, col);
    }
    DrawCube((Vector3){ cx, y + layers * rad * 0.34f + 1.4f, cz }, 0.45f, 3.0f, 0.45f, (Color){ 224, 186, 82, 255 });
}

static void draw_dust2_house(float x, float z, float w, float d, float h, int has_dome, int has_tower, int seed)
{
    Color wall = (seed & 1) ? (Color){ 204, 172, 126, 255 } : (Color){ 186, 152, 108, 255 };
    Color trim = (Color){ 152, 104, 68, 255 };
    Color dark = (Color){ 64, 46, 32, 255 };
    DrawCube((Vector3){ x, h * 0.5f, z }, w, h, d, wall);
    // Stepped sandstone roof parapet
    DrawCube((Vector3){ x, h + 0.45f, z }, w + 0.35f, 0.9f, d + 0.35f, trim);
    DrawCube((Vector3){ x, h + 0.55f, z }, w - 0.8f, 0.9f, d - 0.8f, (Color){ 184, 156, 114, 255 });
    // Exposed dark-oak timber roof beams jutting out along facade
    for (float ox = -w * 0.36f; ox <= w * 0.36f; ox += 2.6f) {
        DrawCube((Vector3){ x + ox, h - 1.6f, z + d * 0.5f + 0.35f }, 0.38f, 0.38f, 0.9f, dark);
        DrawCube((Vector3){ x + ox, h - 1.6f, z - d * 0.5f - 0.35f }, 0.38f, 0.38f, 0.9f, dark);
    }
    // Recessed arched windows along upper story
    for (float ox = -w * 0.32f; ox <= w * 0.32f; ox += 3.8f) {
        DrawCube((Vector3){ x + ox, h * 0.68f, z + d * 0.5f + 0.05f }, 1.25f, 2.0f, 0.18f, (Color){ 52, 42, 34, 255 });
        DrawCube((Vector3){ x + ox, h * 0.68f, z - d * 0.5f - 0.05f }, 1.25f, 2.0f, 0.18f, (Color){ 52, 42, 34, 255 });
    }
    if (has_dome) draw_voxel_dome(x, h + 0.9f, z, w < d ? w * 0.38f : d * 0.38f, (Color){ 224, 198, 150, 255 }, (Color){ 244, 224, 182, 255 });
    if (has_tower) {
        float tw = 4.6f, th = h + 15.0f;
        DrawCube((Vector3){ x + w * 0.25f, th * 0.5f, z }, tw, th, tw, (Color){ 222, 194, 148, 255 });
        DrawCube((Vector3){ x + w * 0.25f, th - 4.0f, z }, tw + 1.4f, 0.9f, tw + 1.4f, trim);
        draw_voxel_dome(x + w * 0.25f, th, z, 2.2f, (Color){ 194, 134, 86, 255 }, (Color){ 234, 196, 104, 255 });
    }
}

static void draw_archway_frame(float cx, float y_bot, float cz, float span, float height, float depth, int along_x)
{
    Color stone = (Color){ 196, 166, 124, 255 };
    Color wood  = (Color){ 96, 66, 40, 255 };
    float hs = span * 0.5f;
    if (along_x) {
        DrawCube((Vector3){ cx - hs, y_bot + height * 0.5f, cz }, 0.65f, height, depth, stone);
        DrawCube((Vector3){ cx + hs, y_bot + height * 0.5f, cz }, 0.65f, height, depth, stone);
        DrawCube((Vector3){ cx, y_bot + height + 0.45f, cz }, span + 1.3f, 0.9f, depth + 0.2f, stone);
        DrawCube((Vector3){ cx - hs + 0.7f, y_bot + height - 0.35f, cz }, 0.9f, 0.7f, depth + 0.1f, wood);
        DrawCube((Vector3){ cx + hs - 0.7f, y_bot + height - 0.35f, cz }, 0.9f, 0.7f, depth + 0.1f, wood);
    } else {
        DrawCube((Vector3){ cx, y_bot + height * 0.5f, cz - hs }, depth, height, 0.65f, stone);
        DrawCube((Vector3){ cx, y_bot + height * 0.5f, cz + hs }, depth, height, 0.65f, stone);
        DrawCube((Vector3){ cx, y_bot + height + 0.45f, cz }, depth + 0.2f, 0.9f, span + 1.3f, stone);
        DrawCube((Vector3){ cx, y_bot + height - 0.35f, cz - hs + 0.7f }, depth + 0.1f, 0.7f, 0.9f, wood);
        DrawCube((Vector3){ cx, y_bot + height - 0.35f, cz + hs - 0.7f }, depth + 0.1f, 0.7f, 0.9f, wood);
    }
}

static void draw_dust2_skyline(const Map *m, int quality)
{
    float W = m->w * MAP_CS(m), H = m->h * MAP_CS(m);
    // Vast desert sand floor extending far past playable borders so map NEVER floats in empty sky!
    DrawPlane((Vector3){ W * 0.5f, -3.5f, H * 0.5f }, (Vector2){ 620.0f, 620.0f }, (Color){ 214, 188, 144, 255 });

    // Distant desert city silhouettes: houses, arches, Arab domes & minarets around ALL 4 sides!
    draw_dust2_house(W * 0.18f, -14.0f, 22.0f, 16.0f, 13.5f, 1, 0, 1);
    draw_dust2_house(W * 0.50f, -18.0f, 26.0f, 18.0f, 15.0f, 0, 1, 2);
    draw_dust2_house(W * 0.84f, -15.0f, 24.0f, 16.0f, 14.0f, 1, 0, 3);
    draw_dust2_house(-14.0f, H * 0.24f, 16.0f, 26.0f, 13.0f, 0, 1, 4);
    draw_dust2_house(-16.0f, H * 0.68f, 18.0f, 28.0f, 12.0f, 1, 0, 5);
    draw_dust2_house(W + 14.0f, H * 0.28f, 18.0f, 24.0f, 14.5f, 1, 0, 6);
    draw_dust2_house(W + 16.0f, H * 0.72f, 18.0f, 26.0f, 13.0f, 0, 1, 7);
    draw_dust2_house(W * 0.28f, H + 15.0f, 26.0f, 16.0f, 12.5f, 0, 0, 8);
    draw_dust2_house(W * 0.76f, H + 16.0f, 24.0f, 16.0f, 13.5f, 1, 0, 9);

    // Iconic Dust2 indoor/outdoor archways & hanging timber beams (pure visual flair, clear sightlines!)
    draw_archway_frame(56.0f, 0.0f, 43.0f, 11.5f, 4.9f, 2.2f, 1);   // Mid Doors archway!
    draw_archway_frame(100.0f, 0.0f, 83.0f, 9.5f, 4.9f, 2.2f, 1);   // Long Doors exit arch!
    draw_archway_frame(40.0f, 0.0f, 34.0f, 8.2f, 4.6f, 2.0f, 0);    // B Doors archway!
    draw_archway_frame(16.0f, 0.0f, 46.0f, 9.5f, 4.8f, 2.0f, 1);    // B Tunnel exit arch!

    if (quality >= 1) {
        // Clean high overhead bazaar beams & thicker festive pennants (kept well clear of Mid camera sightlines!)
        Color beam = (Color){ 88, 58, 34, 255 };
        DrawCube((Vector3){ 56.0f, 6.2f, 48.0f }, 20.0f, 0.44f, 0.44f, beam);
        DrawCube((Vector3){ 56.0f, 6.2f, 55.5f }, 20.0f, 0.44f, 0.44f, beam);
        DrawCube((Vector3){ 96.0f, 6.2f, 60.0f }, 22.0f, 0.38f, 0.38f, beam);
        DrawCube((Vector3){ 96.0f, 6.2f, 68.0f }, 22.0f, 0.38f, 0.38f, beam);
        Color f1 = (Color){ 208, 62, 44, 245 }, f2 = (Color){ 244, 198, 72, 245 };
        for (int i = -4; i <= 4; i++) {
            DrawCube((Vector3){ 56.0f + i * 2.0f, 5.65f, 48.0f }, 1.15f, 0.85f, 0.24f, (i & 1) ? f1 : f2);
            DrawCube((Vector3){ 56.0f + i * 2.0f, 5.65f, 55.5f }, 1.15f, 0.85f, 0.24f, (i & 1) ? f2 : f1);
            DrawCube((Vector3){ 96.0f + i * 2.1f, 5.65f, 60.0f }, 1.15f, 0.85f, 0.24f, (i & 1) ? f2 : f1);
        }
    }
}

static void draw_aimbotz_arena(const Map *m)
{
    float W = m->w * MAP_CS(m), H = m->h * MAP_CS(m), cx = W * 0.5f, cz = H * 0.5f;
    Color steel = (Color){ 58, 66, 78, 255 }, orange = (Color){ 236, 152, 42, 255 };
    // Crisp Aim_Botz distance calibration rings on concrete floor (13.5m / 20.5m / 27.5m)!
    DrawCircle3D((Vector3){ cx, 0.04f, cz }, 13.5f, (Vector3){ 1, 0, 0 }, 90.0f, (Color){ 72, 224, 146, 220 });
    DrawCircle3D((Vector3){ cx, 0.04f, cz }, 20.5f, (Vector3){ 1, 0, 0 }, 90.0f, orange);
    DrawCircle3D((Vector3){ cx, 0.04f, cz }, 27.5f, (Vector3){ 1, 0, 0 }, 90.0f, (Color){ 236, 78, 68, 220 });

    // Open industrial skylight overhead trusses anchored cleanly to perimeter ring beams!
    DrawCube((Vector3){ 1.0f, 11.2f, cz }, 0.9f, 0.9f, H, steel);
    DrawCube((Vector3){ W - 1.0f, 11.2f, cz }, 0.9f, 0.9f, H, steel);
    DrawCube((Vector3){ cx, 11.2f, 1.0f }, W, 0.9f, 0.9f, steel);
    DrawCube((Vector3){ cx, 11.2f, H - 1.0f }, W, 0.9f, 0.9f, steel);
    for (float gx = 16.0f; gx <= W - 16.0f; gx += 16.0f) {
        DrawCube((Vector3){ gx, 11.2f, cz }, 0.65f, 0.65f, H, steel);
        DrawCube((Vector3){ gx, 10.75f, cz }, 0.28f, 0.22f, H, orange);
    }
    for (float gz = 16.0f; gz <= H - 16.0f; gz += 16.0f)
        DrawCube((Vector3){ cx, 11.2f, gz }, W, 0.65f, 0.65f, steel);
    // Clean upper glass railing border around center raised hub platform
    DrawCube((Vector3){ cx, 0.92f, cz - 8.2f }, 16.6f, 0.14f, 0.18f, orange);
    DrawCube((Vector3){ cx, 0.92f, cz + 8.2f }, 16.6f, 0.14f, 0.18f, orange);
    DrawCube((Vector3){ cx - 8.2f, 0.92f, cz }, 0.18f, 0.14f, 16.6f, orange);
    DrawCube((Vector3){ cx + 8.2f, 0.92f, cz }, 0.18f, 0.14f, 16.6f, orange);
    DrawPlane((Vector3){ cx, -0.10f, cz }, (Vector2){ 320.0f, 320.0f }, (Color){ 96, 104, 114, 255 });
}

void map_skyline_draw(const Map *m, int quality)
{
    if (m->index == 0) draw_dust2_skyline(m, quality);
    else draw_aimbotz_arena(m);
}
