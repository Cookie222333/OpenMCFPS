#include "hud_icons.h"

#include "weapons.h"

static void rr(float x, float y, float w, float h, Color c)
{
    DrawRectangleRounded((Rectangle){ x, y, w, h }, 0.25f, 3, c);
}

void hud_draw_weapon_icon(int wid, Rectangle r, Color col)
{
    float cx = r.x + r.width * 0.54f, cy = r.y + r.height * 0.52f;
    float s = r.height * 0.044f;
    if (wid == WEAP_KNIFE) {
        // Sleek angled tactical folding knife silhouette
        DrawLineEx((Vector2){ cx - 12*s, cy + 5*s }, (Vector2){ cx - 2*s, cy + 1*s }, 3.8f*s, col);
        DrawLineEx((Vector2){ cx - 2*s, cy + 1*s }, (Vector2){ cx + 1*s, cy - 1*s }, 5.0f*s, col);
        DrawTriangle((Vector2){ cx + 1*s, cy - 3.2f*s }, (Vector2){ cx + 1*s, cy + 2.2f*s }, (Vector2){ cx + 13*s, cy - 4.5f*s }, col);
        return;
    }
    if (wid == WEAP_C4) {
        rr(cx - 8*s, cy - 5.5f*s, 16*s, 11*s, col);
        DrawRectangle((int)(cx - 5*s), (int)(cy - 3*s), (int)(5*s), (int)(3*s), (Color){ 68, 224, 128, col.a });
        DrawCircle((int)(cx + 4*s), (int)(cy - 1.5f*s), 1.6f*s, (Color){ 255, 62, 52, col.a });
        return;
    }
    WeapCat cat = weapon_category(wid);
    if (cat == WCAT_PISTOL) {
        rr(cx - 8*s, cy - 4.2f*s, 16*s, 4.2f*s, col);           // slide
        if (weapon_def(wid)->silenced) rr(cx + 8*s, cy - 3.5f*s, 6*s, 2.6f*s, col);
        rr(cx - 6.5f*s, cy - 0.5f*s, 4.2f*s, 7.2f*s, col);       // grip
        DrawRectangleLinesEx((Rectangle){ cx - 2.5f*s, cy - 0.2f*s, 3.6f*s, 3.0f*s }, 1.0f, col);
    } else if (cat == WCAT_SNIPER) {
        rr(cx - 17*s, cy - 1.8f*s, 30*s, 3.2f*s, col);           // chassis + stock
        rr(cx - 19*s, cy - 2.4f*s, 3.2f*s, 6.2f*s, col);         // buttpad
        rr(cx + 8*s,  cy - 1.4f*s, 13*s, 1.8f*s, col);           // long barrel
        rr(cx + 20*s, cy - 2.1f*s, 2.5f*s, 3.1f*s, col);         // brake
        rr(cx - 5*s,  cy - 5.4f*s, 14*s, 2.6f*s, col);           // scope tube
        rr(cx - 8*s,  cy + 1.2f*s, 3.6f*s, 5.2f*s, col);         // grip
        rr(cx - 1*s,  cy + 1.2f*s, 4.0f*s, 4.4f*s, col);         // mag
    } else if (cat == WCAT_SMG) {
        rr(cx - 12*s, cy - 3.2f*s, 20*s, 4.2f*s, col);           // compact body
        rr(cx + 8*s,  cy - 2.3f*s, 7*s,  2.2f*s, col);           // barrel
        rr(cx - 10*s, cy + 0.8f*s, 3.4f*s, 5.6f*s, col);         // grip
        rr(cx - 1.5f*s, cy + 0.8f*s, 3.0f*s, 7.6f*s, col);       // vertical SMG mag
        rr(cx - 16*s, cy - 2.6f*s, 4.5f*s, 1.4f*s, col);         // wire stock
    } else if (cat == WCAT_HEAVY) {
        rr(cx - 16*s, cy - 2.6f*s, 24*s, 4.4f*s, col);           // heavy body
        rr(cx + 8*s,  cy - 2.2f*s, 10*s, 2.2f*s, col);           // barrel
        rr(cx - 17*s, cy - 1.8f*s, 5*s,  5.6f*s, col);           // stock
        rr(cx - 4*s,  cy + 1.4f*s, 6.2f*s, 6.2f*s, col);         // box/shell drum
    } else {
        // Classic tactical rifle silhouette (AK/M4 style)
        rr(cx - 18*s, cy - 2.0f*s, 7*s,  5.2f*s, col);           // stock
        rr(cx - 11*s, cy - 2.8f*s, 22*s, 4.0f*s, col);           // receiver + handguard
        rr(cx + 11*s, cy - 2.2f*s, 9*s,  2.0f*s, col);           // barrel
        rr(cx + 19*s, cy - 2.8f*s, 2.2f*s, 3.2f*s, col);         // muzzle brake
        rr(cx - 4*s,  cy - 4.4f*s, 8*s,  1.6f*s, col);           // rail/optic
        rr(cx - 9*s,  cy + 1.0f*s, 3.2f*s, 5.8f*s, col);         // grip
        DrawLineEx((Vector2){ cx - 1*s, cy + 1.2f*s }, (Vector2){ cx + 2.4f*s, cy + 7.2f*s }, 3.2f*s, col); // curved mag!
    }
}

void hud_draw_nade_icon(int type, Rectangle r, Color col)
{
    float cx = r.x + r.width * 0.5f, cy = r.y + r.height * 0.5f, s = r.height * 0.044f;
    if (type == 0) { // HE round pineapple
        DrawCircle((int)cx, (int)(cy + 1.5f*s), 5.6f*s, col);
        rr(cx - 2.2f*s, cy - 6.2f*s, 4.4f*s, 3.0f*s, col);
        DrawLineEx((Vector2){ cx + 1.5f*s, cy - 5.2f*s }, (Vector2){ cx + 5.2f*s, cy - 1.5f*s }, 1.6f*s, col);
    } else if (type == 1) { // Flash slim canister
        rr(cx - 3.4f*s, cy - 6.0f*s, 6.8f*s, 12.6f*s, col);
        DrawRectangle((int)(cx - 3.4f*s), (int)(cy - 1.4f*s), (int)(6.8f*s), (int)(2.4f*s), (Color){ 255, 240, 120, col.a });
    } else if (type == 2) { // Smoke wide cylinder
        rr(cx - 4.4f*s, cy - 5.5f*s, 8.8f*s, 12.0f*s, col);
        DrawCircle((int)cx, (int)(cy - 7.0f*s), 2.4f*s, (Color){ 210, 224, 236, (unsigned char)(col.a * 0.7f) });
    } else { // Molotov bottle + bright flame wick!
        rr(cx - 3.8f*s, cy - 1.0f*s, 7.6f*s, 8.0f*s, col);
        rr(cx - 1.8f*s, cy - 5.5f*s, 3.6f*s, 5.2f*s, col);
        DrawTriangle((Vector2){ cx - 2.6f*s, cy - 5.5f*s }, (Vector2){ cx + 2.6f*s, cy - 5.5f*s }, (Vector2){ cx, cy - 10.2f*s }, (Color){ 255, 168, 46, col.a });
    }
}
