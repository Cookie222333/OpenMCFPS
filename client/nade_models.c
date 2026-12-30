#include "nade_models.h"

#include <math.h>
#include "rlgl.h"
#include "mc_model.h"
#include "protocol.h"

static void draw_nade_body(int type, float time_sec)
{
    if (type == NADE_HE) {
        // Olive-drab segmented fragmentation body, yellow hazard band, brass spoon & pin ring
        DrawCube((Vector3){ 0, 0.00f, 0 }, 0.14f, 0.18f, 0.14f, (Color){ 68, 92, 54, 255 });
        DrawCube((Vector3){ 0, 0.00f, 0 }, 0.16f, 0.03f, 0.16f, (Color){ 214, 186, 52, 255 });
        DrawCube((Vector3){ 0, 0.06f, 0 }, 0.155f, 0.022f, 0.155f, (Color){ 52, 70, 42, 255 });
        DrawCube((Vector3){ 0,-0.06f, 0 }, 0.155f, 0.022f, 0.155f, (Color){ 52, 70, 42, 255 });
        DrawCube((Vector3){ 0, 0.11f, 0 }, 0.08f, 0.055f, 0.08f, (Color){ 108, 114, 120, 255 });
        DrawCube((Vector3){ 0.085f, 0.03f, 0 }, 0.024f, 0.18f, 0.042f, (Color){ 148, 154, 162, 255 });
        DrawCube((Vector3){ -0.055f, 0.125f, 0.02f }, 0.046f, 0.046f, 0.014f, (Color){ 210, 214, 222, 255 });
    } else if (type == NADE_FLASH) {
        // Brushed aluminum cylindrical stun grenade with dual blue stripes & vent cap
        DrawCube((Vector3){ 0, 0.00f, 0 }, 0.115f, 0.24f, 0.115f, (Color){ 198, 204, 214, 255 });
        DrawCube((Vector3){ 0, 0.06f, 0 }, 0.126f, 0.032f, 0.126f, (Color){ 56, 132, 218, 255 });
        DrawCube((Vector3){ 0,-0.06f, 0 }, 0.126f, 0.026f, 0.126f, (Color){ 56, 132, 218, 255 });
        DrawCube((Vector3){ 0, 0.13f, 0 }, 0.122f, 0.032f, 0.122f, (Color){ 72, 78, 86, 255 });
        DrawCube((Vector3){ 0,-0.13f, 0 }, 0.122f, 0.032f, 0.122f, (Color){ 72, 78, 86, 255 });
        DrawCube((Vector3){ 0.072f, 0.04f, 0 }, 0.022f, 0.19f, 0.036f, (Color){ 122, 128, 138, 255 });
        DrawCube((Vector3){ -0.045f, 0.14f, 0.02f }, 0.042f, 0.042f, 0.012f, (Color){ 224, 228, 236, 255 });
    } else if (type == NADE_SMOKE) {
        // Matte tactical gray smoke canister with red identification band & top emitter
        DrawCube((Vector3){ 0, 0.00f, 0 }, 0.12f, 0.26f, 0.12f, (Color){ 86, 94, 104, 255 });
        DrawCube((Vector3){ 0, 0.07f, 0 }, 0.132f, 0.036f, 0.132f, (Color){ 198, 62, 54, 255 });
        DrawCube((Vector3){ 0,-0.02f, 0 }, 0.128f, 0.022f, 0.128f, (Color){ 214, 218, 224, 255 });
        DrawCube((Vector3){ 0, 0.14f, 0 }, 0.11f, 0.03f, 0.11f, (Color){ 54, 58, 66, 255 });
        DrawCube((Vector3){ 0.074f, 0.05f, 0 }, 0.022f, 0.19f, 0.038f, (Color){ 156, 162, 170, 255 });
        DrawCube((Vector3){ -0.045f, 0.15f, 0.02f }, 0.042f, 0.042f, 0.012f, (Color){ 224, 228, 236, 255 });
    } else {
        // Amber glass incendiary bottle with neck, cloth rag wick & flickering flame
        DrawCube((Vector3){ 0,-0.05f, 0 }, 0.13f, 0.18f, 0.13f, (Color){ 196, 104, 34, 215 });
        DrawCube((Vector3){ 0,-0.07f, 0 }, 0.11f, 0.12f, 0.11f, (Color){ 234, 146, 36, 235 });
        DrawCube((Vector3){ 0, 0.06f, 0 }, 0.088f, 0.05f, 0.088f, (Color){ 186, 114, 48, 220 });
        DrawCube((Vector3){ 0, 0.12f, 0 }, 0.056f, 0.10f, 0.056f, (Color){ 176, 128, 72, 220 });
        DrawCube((Vector3){ 0, 0.18f, 0 }, 0.046f, 0.05f, 0.046f, (Color){ 232, 222, 198, 255 });
        float f = 0.045f + sinf(time_sec * 18.0f) * 0.014f;
        DrawCube((Vector3){ 0, 0.22f + f * 0.4f, 0 }, f * 1.1f, f * 1.8f, f * 1.1f, (Color){ 255, 168, 38, 235 });
        DrawCube((Vector3){ 0, 0.21f, 0 }, f * 0.65f, f * 1.0f, f * 0.65f, (Color){ 255, 240, 142, 245 });
    }
}

void nade_draw_world(int type, Vector3 pos, float scale, float time_sec)
{
    rlPushMatrix();
    rlTranslatef(pos.x, pos.y + 0.10f, pos.z);
    rlRotatef(time_sec * 180.0f, 0.6f, 1.0f, 0.3f);
    rlScalef(scale, scale, scale);
    draw_nade_body(type, time_sec);
    rlPopMatrix();
}

void nade_draw_viewmodel(int type, float walk_bob, float equip_t, float inspect_t,
                         float strafe_lean, const McSkin *skin, float time_sec)
{
    if (type < 0 || type > 3) return;
    Camera3D vm = { {0, 0, 0}, {0, 0, 1}, {0, 1, 0}, 58.0f, CAMERA_PERSPECTIVE };
    float bx = cosf(walk_bob) * 0.012f - strafe_lean * 0.020f;
    float by = fabsf(sinf(walk_bob)) * 0.014f;
    float eq = equip_t * equip_t * (3.0f - 2.0f * equip_t);
    float insp = inspect_t > 0.001f ? sinf((1.0f - inspect_t) * 3.14159f) : 0.0f;

    BeginMode3D(vm);
    rlPushMatrix();
    rlTranslatef(-0.18f + bx + insp * 0.06f, -0.145f - by - eq * 0.20f + insp * 0.05f, 0.36f);
    rlRotatef(18.0f + insp * 45.0f, 0, 1, 0);
    rlRotatef(-10.0f + eq * 28.0f, 1, 0, 0);
    rlRotatef(-strafe_lean * 6.0f + insp * 24.0f, 0, 0, 1);

    if (skin) {
        rlPushMatrix();
        rlTranslatef(-0.015f, -0.055f, -0.105f);
        rlRotatef(16.0f, 1, 0, 0);
        rlRotatef(6.0f, 0, 1, 0);
        mc_draw_fp_arm(skin, 0, 0.90f);
        rlPopMatrix();
    }
    rlPushMatrix();
    rlTranslatef(0.01f, 0.048f, 0.045f);
    rlRotatef(insp * 360.0f, 0, 1, 0);
    rlScalef(0.62f, 0.62f, 0.62f);
    draw_nade_body(type, time_sec);
    rlPopMatrix();
    rlPopMatrix();
    EndMode3D();
}
