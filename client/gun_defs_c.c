#include "gun_defs.h"
#include "weapons.h"

// High-detail Rifles & Snipers (24..34): Galil, FAMAS, AK-47, M4A4, M4A1-S, SG553, AUG, SSG08, AWP, G3SG1, SCAR-20.
static VxBuild rf_buf;

static void build_rifle(VxBuild *b, int br, int bg, int bb, int hr, int hg, int hb, int ar, int ag, int ab,
                        int wood, int silenced, int bullpup, int curved_mag, float bbl_end)
{
    float z0 = bullpup ? -13.0f : -6.8f;
    float z1 = bullpup ?  11.6f :  6.2f;
    vxb_add(b, 0, -1.26f,-0.85f, z0, 1.26f, 2.38f, z1, br,bg,bb, 0);
    vxb_add(b, 0, -1.32f, 1.38f, z0+0.6f, 1.32f, 2.02f, z1+7.2f, ar,ag,ab, 0);
    vxb_add(b, 0, -1.38f,-0.15f,-4.8f, 1.38f, 0.45f,-3.6f, 188,196,210, 0); // receiver rivets & selector
    vxb_add(b, 0, -1.38f, 0.30f, 3.8f, 1.38f, 0.85f, 4.9f, 188,196,210, 0);
    vxb_add(b, 0, -0.34f,-2.35f,-2.2f, 0.34f,-1.92f, 0.6f, 34,38,46, 0);  // trigger guard
    vxb_add(b, 0, -0.18f,-1.65f,-1.1f, 0.18f,-0.78f,-0.4f, 196,204,218, 0);// steel trigger
    if (!bullpup) {
        vxb_add(b, 0, -1.04f,-2.7f,-17.0f, 1.04f, 1.85f, z0, wood ? 146 : 44, wood ? 84 : 48, wood ? 42 : 56, wood ? 2 : 0);
        vxb_add(b, 0, -1.08f, 0.5f,-15.8f, 1.08f, 2.05f,-9.4f, wood ? 158 : 54, wood ? 92 : 60, wood ? 46 : 68, wood ? 2 : 0); // cheek comb
        vxb_add(b, 0, -1.16f,-3.2f,-18.2f, 1.16f, 2.05f,-16.7f, 26,30,36, 7); // buttpad ribs
        vxb_add(b, 0, -0.45f,-3.1f,-15.2f, 0.45f,-2.5f,-13.8f, 168,176,188, 0); // sling loop
        vxb_add(b, 0, -1.24f,-0.80f, z1, 1.24f, 1.18f, 15.8f, hr,hg,hb, wood ? 2 : 6); // lower handguard
        vxb_add(b, 0, -1.10f, 1.22f, z1+0.4f, 1.10f, 2.28f, 15.0f, wood ? hr+10 : hr, wood ? hg+8 : hg, wood ? hb+4 : hb, wood ? 2 : 6); // upper gas-tube cover
        vxb_add(b, 0, -0.78f, 1.72f, 15.0f, 0.78f, 2.52f, 19.6f, 54,60,70, 0); // gas tube
        vxb_add(b, 0, -0.92f, 0.42f, 18.8f, 0.92f, 2.65f, 20.6f, 42,46,54, 0); // gas block collar
    } else {
        vxb_add(b, 0, -1.36f,-1.95f,-14.2f, 1.36f, 2.75f,-12.3f, 28,32,38, 7);
    }
    vxb_add(b, 0, -0.88f,-5.5f, bullpup ? -1.8f : -5.8f, 0.88f,-0.6f, bullpup ? 1.4f : -2.6f, wood ? 126 : 38, wood ? 70 : 42, wood ? 36 : 50, 7);
    vxb_add(b, 0, -0.80f, 2.38f, z0+1.2f, 0.80f, 2.86f, bullpup ? 9.2f : 14.8f, 36,40,48, 5); // dense Picatinny rail
    float bstart = bullpup ? z1 : 15.6f;
    vxb_add(b, 0, -0.58f, 0.42f, bstart, 0.58f, 1.62f, bbl_end, 76,84,96, 0);
    vxb_add(b, 0, -0.34f, 1.55f, bbl_end-3.4f, 0.34f, 3.35f, bbl_end-2.0f, 42,46,54, 0); // front sight tower
    vxb_add(b, 0, -0.68f, 2.15f, bbl_end-3.2f, 0.68f, 3.05f, bbl_end-2.2f, 36,40,48, 0); // sight wings
    if (silenced) {
        vxb_add(b, 0, -0.98f, 0.14f, bbl_end-9.8f, 0.98f, 1.88f, bbl_end+1.6f, 34,38,46, 6);
        vxb_add(b, 0, -1.04f, 0.08f, bbl_end-9.6f, 1.04f, 1.94f, bbl_end-7.8f, 52,58,68, 7);
    } else {
        vxb_add(b, 0, -0.84f, 0.24f, bbl_end, 0.84f, 1.82f, bbl_end+2.6f, 44,48,56, 0);
        vxb_add(b, 0, -0.92f, 0.55f, bbl_end+0.6f, 0.92f, 1.50f, bbl_end+1.6f, 22,26,32, 0); // muzzle brake vents
    }
    vxb_add(b, 1,  1.26f, 1.18f, 0.8f, 2.30f, 1.88f, 2.6f, 196,204,218, 0);
    vxb_add(b, 1,  2.10f, 1.02f, 0.5f, 2.52f, 2.04f, 1.5f, 42,46,54, 0); // charging knob
    if (curved_mag) {
        float mz = bullpup ? -9.6f : 0.8f;
        vxb_add(b, 2, -0.84f,-4.2f, mz, 0.84f,-0.6f, mz+3.4f, 58,64,74, 0);
        vxb_add(b, 2, -0.90f,-4.0f, mz+0.8f, 0.90f,-0.8f, mz+1.5f, 42,46,54, 0); // mag rib 1
        vxb_add(b, 2, -0.82f,-7.2f, mz+1.0f, 0.82f,-3.8f, mz+4.3f, 54,60,70, 0);
        vxb_add(b, 2, -0.88f,-6.8f, mz+1.9f, 0.88f,-4.1f, mz+2.6f, 40,44,52, 0); // mag rib 2
        vxb_add(b, 2, -0.88f,-9.8f, mz+2.2f, 0.88f,-6.8f, mz+5.6f, ar,ag,ab, 0);
    } else {
        float mz = bullpup ? -9.8f : 0.8f;
        vxb_add(b, 2, -0.82f,-7.8f, mz, 0.82f,-0.6f, mz+3.2f, 66,74,86, 0);
        vxb_add(b, 2, -0.90f,-6.6f, mz+0.8f, 0.90f,-1.6f, mz+2.4f, 48,54,64, 7); // waffle mag texture
        vxb_add(b, 2, -0.90f,-8.6f, mz-0.2f, 0.90f,-7.7f, mz+3.4f, ar,ag,ab, 0);
    }
}

static void build_sniper(VxBuild *b, int br, int bg, int bb, int ar, int ag, int ab, int semi, float blen)
{
    vxb_add(b, 0, -1.26f,-0.85f,-9.0f, 1.26f, 2.25f,12.8f, br,bg,bb, 0);
    vxb_add(b, 0, -1.12f,-2.25f,-18.8f,1.12f, 1.85f,-9.0f, br-8,bg-8,bb-8, 0);
    vxb_add(b, 0, -1.18f,-2.55f,-19.8f,1.18f, 2.05f,-18.6f, 30,34,42, 0);
    vxb_add(b, 0, -0.92f,-5.2f,-6.2f, 0.92f,-0.8f,-2.8f, 38,42,50, 3);
    vxb_add(b, 0, -0.82f, 2.25f,-5.0f, 0.82f, 2.68f,11.6f, 36,40,48, 5);
    vxb_add(b, 0, -0.66f, 0.58f,12.8f, 0.66f, 1.95f, blen, 60,66,76, 6);
    vxb_add(b, 0, -1.10f, 0.36f, blen, 1.10f, 2.24f, blen+3.6f, 36,40,48, 0);
    // Heavy stepped telescopic scope + dual bolted rings + 3 turret drums + sunshade!
    vxb_add(b, 0, -0.86f, 2.68f,-3.2f, 0.86f, 3.88f,-1.1f, 44,48,56, 0);
    vxb_add(b, 0, -0.94f, 3.12f,-2.7f, 0.94f, 3.60f,-1.6f, 194,202,216, 0); // ring bolt 1
    vxb_add(b, 0, -0.86f, 2.68f, 4.4f, 0.86f, 3.88f, 6.5f, 44,48,56, 0);
    vxb_add(b, 0, -0.94f, 3.12f, 4.9f, 0.94f, 3.60f, 6.0f, 194,202,216, 0);  // ring bolt 2
    vxb_add(b, 0, -1.04f, 3.55f,-5.2f, 1.04f, 5.38f, 8.0f, 34,38,46, 0);
    vxb_add(b, 0, -1.38f, 3.18f, 7.8f, 1.38f, 5.76f,12.6f, ar,ag,ab, 0);     // bell housing
    vxb_add(b, 0, -1.48f, 3.08f,11.6f, 1.48f, 5.86f,14.2f, 26,30,36, 0);     // sunshade rim
    vxb_add(b, 0, -1.24f, 3.28f,-8.4f, 1.24f, 5.64f,-5.2f, 44,50,60, 7);     // ocular zoom ring
    vxb_add(b, 0, -0.50f, 5.38f, 0.0f, 0.50f, 6.32f, 1.8f, 72,78,88, 7);     // elevation turret
    vxb_add(b, 0,  1.04f, 4.04f, 0.0f, 1.78f, 4.94f, 1.8f, 72,78,88, 7);     // windage turret
    vxb_add(b, 0, -1.78f, 4.04f, 0.0f,-1.04f, 4.94f, 1.8f, 72,78,88, 7);     // parallax drum
    vxb_add(b, 0, -1.16f, 1.85f,-16.8f, 1.16f, 2.35f,-11.0f, 30,34,42, 0);   // cheek riser pad
    vxb_add(b, 0, -1.42f,-1.55f, 9.0f,-0.80f,-0.78f,18.2f, 42,46,54, 0);     // bipod L
    vxb_add(b, 0,  0.80f,-1.55f, 9.0f, 1.42f,-0.78f,18.2f, 42,46,54, 0);     // bipod R
    vxb_add(b, 0, -1.56f,-1.75f,17.2f,-0.70f,-0.65f,19.0f, 26,30,36, 0);     // bipod foot L
    vxb_add(b, 0,  0.70f,-1.75f,17.2f, 1.56f,-0.65f,19.0f, 26,30,36, 0);     // bipod foot R
    vxb_add(b, 1,  1.22f, 1.12f,-3.6f, 2.55f, 1.76f,-2.6f, 202,210,224, 0);  // bolt handle
    vxb_add(b, 1,  2.35f, 0.88f,-3.9f, 3.05f, 1.98f,-2.3f, 224,232,244, 0);  // bolt knob ball!
    vxb_add(b, 2, -0.90f, semi ? -6.4f : -4.4f,-0.4f, 0.90f,-0.6f, semi ? 5.2f : 4.5f, 52,58,66, 0);
}

int gun_defs_a(int id, const VoxelBox **out_boxes, int *out_count,
               float *out_muzzle_y, float *out_muzzle_z, float *out_unit, float *out_oy, float *out_oz);
int gun_defs_b(int id, const VoxelBox **out_boxes, int *out_count,
               float *out_muzzle_y, float *out_muzzle_z, float *out_unit, float *out_oy, float *out_oz);

void gun_defs_get(int id, const VoxelBox **out_boxes, int *out_count,
                  float *out_muzzle_y, float *out_muzzle_z, float *out_unit,
                  float *out_optic_y, float *out_optic_z)
{
    if (gun_defs_a(id, out_boxes, out_count, out_muzzle_y, out_muzzle_z, out_unit, out_optic_y, out_optic_z)) return;
    if (gun_defs_b(id, out_boxes, out_count, out_muzzle_y, out_muzzle_z, out_unit, out_optic_y, out_optic_z)) return;

    rf_buf.n = 0; *out_unit = 0.020f;
    *out_muzzle_y = 0.022f; *out_optic_y = 0.086f; *out_optic_z = 0.012f;

    switch (id) {
    case WEAP_GALIL:  build_rifle(&rf_buf, 74,78,68, 62,66,58, 196,158,62, 0, 0, 0, 1, 23.8f); *out_muzzle_z = 0.52f; break;
    case WEAP_FAMAS:  build_rifle(&rf_buf, 208,214,224, 62,68,78, 232,178,48, 0, 0, 1, 0, 21.8f); *out_muzzle_z = 0.49f; break;
    case WEAP_AK47:   build_rifle(&rf_buf, 50,56,66, 152,90,46, 198,116,54, 1, 0, 0, 1, 24.4f); *out_muzzle_z = 0.54f; break;
    case WEAP_M4A4:   build_rifle(&rf_buf, 64,70,80, 52,58,68, 214,174,64, 0, 0, 0, 0, 25.0f); *out_muzzle_z = 0.55f; break;
    case WEAP_M4A1S:  build_rifle(&rf_buf, 54,62,74, 46,52,62, 58,154,238, 0, 1, 0, 0, 30.8f); *out_muzzle_z = 0.65f; break;
    case WEAP_SG553:  build_rifle(&rf_buf, 64,76,62, 52,60,50, 96,184,78,  0, 0, 0, 1, 24.8f); *out_muzzle_z = 0.54f; break;
    case WEAP_AUG:    build_rifle(&rf_buf, 118,128,96, 86,96,70, 68,184,122, 0, 0, 1, 0, 23.6f); *out_muzzle_z = 0.52f; break;
    case WEAP_SSG08:  build_sniper(&rf_buf, 92,102,114, 72,82,96, 0, 32.0f); *out_muzzle_y = 0.028f; *out_muzzle_z = 0.72f; break;
    case WEAP_AWP:    build_sniper(&rf_buf, 82,106,68, 46,52,62, 0, 35.4f); *out_muzzle_y = 0.028f; *out_muzzle_z = 0.80f; break;
    case WEAP_G3SG1:  build_sniper(&rf_buf, 134,116,84, 58,54,48, 1, 31.2f); *out_muzzle_y = 0.028f; *out_muzzle_z = 0.70f; break;
    case WEAP_SCAR20: build_sniper(&rf_buf, 168,150,108, 66,62,54, 1, 30.6f); *out_muzzle_y = 0.028f; *out_muzzle_z = 0.69f; break;
    default:          build_rifle(&rf_buf, 50,56,66, 152,90,46, 198,116,54, 1, 0, 0, 1, 24.4f); *out_muzzle_z = 0.54f; break;
    }
    *out_boxes = rf_buf.buf; *out_count = rf_buf.n;
}
