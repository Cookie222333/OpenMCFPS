#include "map_props.h"

#include <math.h>
#include "raylib.h"
#include "rlgl.h"
#include "voxel_map.h"

static void draw_tactical_car(float x, float y, float z, uint8_t rot)
{
    rlPushMatrix();
    rlTranslatef(x, y, z);
    rlRotatef((float)(rot & 3) * 90.0f, 0, 1, 0);
    // Lower chassis & bumpers (weathered desert tactical SUV/sedan)
    DrawCube((Vector3){ 0, 0.52f, 0 }, 1.72f, 0.56f, 1.92f, (Color){ 88, 108, 126, 255 });
    DrawCube((Vector3){ 0, 0.30f, 0.96f }, 1.76f, 0.24f, 0.14f, (Color){ 48, 52, 58, 255 });
    DrawCube((Vector3){ 0, 0.30f,-0.96f }, 1.76f, 0.24f, 0.14f, (Color){ 48, 52, 58, 255 });
    // Cabin & dark tinted windshield
    DrawCube((Vector3){ 0, 1.04f, -0.10f }, 1.50f, 0.50f, 1.12f, (Color){ 72, 90, 106, 255 });
    DrawCube((Vector3){ 0, 1.02f, -0.10f }, 1.54f, 0.36f, 0.92f, (Color){ 32, 46, 60, 255 });
    DrawCube((Vector3){ 0, 1.02f, -0.10f }, 1.32f, 0.36f, 1.16f, (Color){ 32, 46, 60, 255 });
    // 4 blocky MC wheels + headlights
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sz = -1; sz <= 1; sz += 2) {
            DrawCube((Vector3){ sx * 0.84f, 0.26f, sz * 0.62f }, 0.22f, 0.48f, 0.48f, (Color){ 28, 30, 34, 255 });
            DrawCube((Vector3){ sx * 0.88f, 0.26f, sz * 0.62f }, 0.18f, 0.22f, 0.22f, (Color){ 152, 160, 170, 255 });
        }
        DrawCube((Vector3){ sx * 0.58f, 0.56f, 0.97f }, 0.28f, 0.16f, 0.06f, (Color){ 245, 232, 175, 255 });
        DrawCube((Vector3){ sx * 0.58f, 0.56f,-0.97f }, 0.28f, 0.16f, 0.06f, (Color){ 210, 48, 42, 255 });
    }
    rlPopMatrix();
}

static void draw_palm_tree(float x, float y, float z)
{
    // Segmented curved MC palm trunk + lush desert fronds
    for (int i = 0; i < 6; i++) {
        float ox = (float)i * 0.08f;
        DrawCube((Vector3){ x + ox, y + 0.45f + i * 0.85f, z }, 0.46f - i * 0.03f, 0.88f, 0.46f - i * 0.03f,
                 (i & 1) ? (Color){ 136, 96, 62, 255 } : (Color){ 118, 82, 50, 255 });
    }
    float tx = x + 0.44f, ty = y + 5.55f;
    DrawCube((Vector3){ tx, ty, z }, 0.85f, 0.55f, 0.85f, (Color){ 72, 128, 56, 255 });
    static const float DX[4] = { 1, -1, 0, 0 };
    static const float DZ[4] = { 0, 0, 1, -1 };
    for (int d = 0; d < 4; d++) {
        DrawCube((Vector3){ tx + DX[d] * 1.15f, ty + 0.15f, z + DZ[d] * 1.15f },
                 DX[d] ? 1.8f : 0.72f, 0.22f, DZ[d] ? 1.8f : 0.72f, (Color){ 84, 146, 62, 255 });
        DrawCube((Vector3){ tx + DX[d] * 2.15f, ty - 0.35f, z + DZ[d] * 2.15f },
                 DX[d] ? 0.9f : 0.52f, 0.32f, DZ[d] ? 0.9f : 0.52f, (Color){ 64, 118, 48, 255 });
    }
}

static void draw_canopy(float x, float y, float z, int idx, MapTheme theme)
{
    Color c1 = (theme == THEME_MIRAGE) ? (Color){ 46, 134, 152, 255 } : (Color){ 194, 68, 50, 255 };
    Color c2 = (Color){ 236, 220, 182, 255 };
    for (int s = -2; s <= 2; s++) {
        Color strip = ((s + idx) & 1) ? c1 : c2;
        DrawCube((Vector3){ x + s * 0.54f, y + 3.15f, z }, 0.54f, 0.14f, 2.75f, strip);
    }
    Color pole = (Color){ 112, 76, 44, 255 };
    DrawCube((Vector3){ x - 1.25f, y + 1.58f, z - 1.25f }, 0.14f, 3.16f, 0.14f, pole);
    DrawCube((Vector3){ x + 1.25f, y + 1.58f, z - 1.25f }, 0.14f, 3.16f, 0.14f, pole);
    DrawCube((Vector3){ x - 1.25f, y + 1.58f, z + 1.25f }, 0.14f, 3.16f, 0.14f, pole);
    DrawCube((Vector3){ x + 1.25f, y + 1.58f, z + 1.25f }, 0.14f, 3.16f, 0.14f, pole);
}

static void draw_site_marker(float x, float y, float z, int is_b, float t)
{
    Color sc = is_b ? (Color){ 246, 184, 48, 255 } : (Color){ 236, 74, 60, 255 };
    Color glow = { sc.r, sc.g, sc.b, (unsigned char)(115 + (int)(sinf(t * 3.5f) * 35.0f)) };
    // Crisp tactical floor boundary frame + corner posts for unmistakable bomb-plant zone!
    float hs = 3.8f;
    DrawCube((Vector3){ x, y + 0.03f, z - hs }, hs * 2.0f, 0.05f, 0.22f, sc);
    DrawCube((Vector3){ x, y + 0.03f, z + hs }, hs * 2.0f, 0.05f, 0.22f, sc);
    DrawCube((Vector3){ x - hs, y + 0.03f, z }, 0.22f, 0.05f, hs * 2.0f, sc);
    DrawCube((Vector3){ x + hs, y + 0.03f, z }, 0.22f, 0.05f, hs * 2.0f, sc);
    DrawCube((Vector3){ x, y + 0.02f, z }, 1.6f, 0.04f, 1.6f, glow);
    // Subtle translucent vertical corner markers
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sz = -1; sz <= 1; sz += 2) {
            DrawCube((Vector3){ x + sx * hs, y + 0.35f, z + sz * hs }, 0.18f, 0.70f, 0.18f, sc);
        }
    }
}

void map_props_draw(const Map *m, int quality, float time_sec)
{
    for (int i = 0; i < m->prop_count; i++) {
        const MapProp *p = &m->props[i];
        if (p->type == PROP_SIGN_A || p->type == PROP_SIGN_B) {
            draw_site_marker(p->x, p->y, p->z, p->type == PROP_SIGN_B, time_sec);
            continue;
        }
        if (quality == 0 && p->type != PROP_CAR) continue;
        if (voxel_map_is_loaded()) continue;
        if (p->type == PROP_CANOPY) {
            draw_canopy(p->x, p->y, p->z, i, m->theme);
        } else if (p->type == PROP_LANTERN) {
            DrawCube((Vector3){ p->x, p->y + 1.05f, p->z }, 0.20f, 2.10f, 0.20f, (Color){ 64, 68, 76, 255 });
            DrawCube((Vector3){ p->x, p->y + 2.25f, p->z }, 0.44f, 0.46f, 0.44f, (Color){ 255, 224, 134, 255 });
            DrawCube((Vector3){ p->x, p->y + 2.54f, p->z }, 0.56f, 0.12f, 0.56f, (Color){ 52, 56, 64, 255 });
        } else if (p->type == PROP_CAR) {
            draw_tactical_car(p->x, p->y, p->z, p->rot);
        } else if (p->type == PROP_PALM) {
            draw_palm_tree(p->x, p->y, p->z);
        }
    }
}
