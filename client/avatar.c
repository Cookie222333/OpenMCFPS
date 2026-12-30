#include "avatar.h"

#include <stdio.h>
#include <string.h>
#include "mc_skin.h"

static Texture2D custom_tex;
static int       has_custom = 0;
static char      loaded_path[260];

void avatar_init(void) { has_custom = 0; loaded_path[0] = '\0'; }

void avatar_clear_custom(void)
{
    if (has_custom) { UnloadTexture(custom_tex); has_custom = 0; }
    loaded_path[0] = '\0';
}

int avatar_has_custom(void) { return has_custom; }

int avatar_load_custom(const char *path)
{
    if (!path || !path[0]) { avatar_clear_custom(); return 0; }
    if (has_custom && !strcmp(path, loaded_path)) return 1;
    if (!FileExists(path)) return 0;

    Image img = LoadImage(path);
    if (!img.data || img.width <= 0 || img.height <= 0) { UnloadImage(img); return 0; }
    // Center square crop and resize cleanly to 64x64 for crisp lightweight HUD display!
    int side = img.width < img.height ? img.width : img.height;
    int ox = (img.width - side) / 2, oy = (img.height - side) / 2;
    ImageCrop(&img, (Rectangle){ (float)ox, (float)oy, (float)side, (float)side });
    ImageResize(&img, 64, 64);

    avatar_clear_custom();
    custom_tex = LoadTextureFromImage(img);
    SetTextureFilter(custom_tex, TEXTURE_FILTER_BILINEAR);
    UnloadImage(img);
    snprintf(loaded_path, sizeof loaded_path, "%s", path);
    has_custom = 1;
    return 1;
}

void avatar_shutdown(void) { avatar_clear_custom(); }

void avatar_draw(const char *mc_name, int is_local, int frame_style, Rectangle dst, int dead)
{
    static const Color FRAMES[4] = {
        { 124, 152, 186, 235 }, { 72, 224, 146, 255 }, { 246, 198, 64, 255 }, { 238, 86, 76, 255 }
    };
    Color tint = dead ? (Color){ 95, 95, 102, 210 } : WHITE;
    DrawRectangleRec(dst, (Color){ 16, 22, 32, 235 });

    if (is_local && has_custom && custom_tex.id > 0) {
        DrawTexturePro(custom_tex, (Rectangle){ 0, 0, (float)custom_tex.width, (float)custom_tex.height },
                       dst, (Vector2){ 0, 0 }, 0.0f, tint);
    } else {
        const McSkin *sk = mc_skin_get(mc_name && mc_name[0] ? mc_name : "Steve");
        if (sk && sk->skin.id > 0) {
            // Crisp 8x8 MC skin face + optional 8x8 hat layer overlay!
            DrawTexturePro(sk->skin, (Rectangle){ 8, 8, 8, 8 }, dst, (Vector2){ 0, 0 }, 0.0f, tint);
            if (sk->has_hat)
                DrawTexturePro(sk->skin, (Rectangle){ 40, 8, 8, 8 }, dst, (Vector2){ 0, 0 }, 0.0f, tint);
        }
    }

    Color bd = is_local ? FRAMES[(frame_style % 4 + 4) % 4] : (dead ? (Color){ 68, 68, 76, 200 } : (Color){ 104, 124, 150, 210 });
    DrawRectangleLinesEx(dst, is_local ? 2.0f : 1.0f, bd);

    if (dead) {
        DrawRectangleRec(dst, (Color){ 12, 12, 18, 130 });
        DrawLineEx((Vector2){ dst.x + 5, dst.y + 5 }, (Vector2){ dst.x + dst.width - 5, dst.y + dst.height - 5 },
                   2.2f, (Color){ 235, 68, 62, 225 });
        DrawLineEx((Vector2){ dst.x + dst.width - 5, dst.y + 5 }, (Vector2){ dst.x + 5, dst.y + dst.height - 5 },
                   2.2f, (Color){ 235, 68, 62, 225 });
    }
}
