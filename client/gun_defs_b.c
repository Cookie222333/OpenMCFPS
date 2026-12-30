#include "gun_defs.h"
#include "weapons.h"

// High-detail SMGs (11..17) & Heavy Shotguns/LMGs (18..23).
static VxBuild sh_buf;

static void build_smg(VxBuild *b, int br, int bg, int bb, int ar, int ag, int ab,
                      float rec_z0, float rec_z1, float bbl_len, int sil, int drum, int stock, int top_mag)
{
    vxb_add(b, 0, -1.24f,-1.0f, rec_z0, 1.24f, 2.72f, rec_z1, br,bg,bb, 0);
    vxb_add(b, 0, -1.34f, 0.8f, rec_z0+1.2f, 1.34f, 1.55f, rec_z1-1.0f, ar,ag,ab, 0);
    vxb_add(b, 0, -1.36f, 0.0f, -2.6f, 1.36f, 0.45f, -0.8f, 188,196,210, 0); // selector & rivets
    vxb_add(b, 0, -0.34f,-2.35f,-1.4f, 0.34f,-1.95f, 1.2f, 34,38,46, 0);   // trigger guard
    vxb_add(b, 0, -0.18f,-1.65f,-0.5f, 0.18f,-0.85f, 0.1f, 188,196,210, 0); // trigger
    vxb_add(b, 0, -0.90f,-5.0f,-4.4f, 0.90f,-0.8f,-1.4f, 36,40,48, 7);
    if (stock) {
        vxb_add(b, 0, -0.88f, 0.4f, rec_z0-0.8f, 0.88f, 2.4f, rec_z0+0.2f, 30,34,42, 0); // folding hinge
        vxb_add(b, 0, -0.58f, 0.7f, rec_z0-7.2f, -0.18f, 2.2f, rec_z0, 42,46,54, 0);
        vxb_add(b, 0,  0.18f, 0.7f, rec_z0-7.2f,  0.58f, 2.2f, rec_z0, 42,46,54, 0);
        vxb_add(b, 0, -0.86f,-0.8f, rec_z0-8.4f,  0.86f, 2.6f, rec_z0-6.8f, 28,32,38, 7);
    }
    vxb_add(b, 0, -0.78f, 0.4f, rec_z1, 0.78f, 1.85f, rec_z1+bbl_len, sil ? 34 : 68, sil ? 40 : 76, sil ? 48 : 88, 6);
    vxb_add(b, 0, -0.90f, 0.25f, rec_z1+bbl_len-0.6f, 0.90f, 2.0f, rec_z1+bbl_len+1.2f, 36,40,48, 0); // muzzle collar
    vxb_add(b, 0, -0.80f, 2.72f, rec_z0+1.0f, 0.80f, 3.16f, rec_z1-0.6f, 36,40,48, 5); // dense Picatinny rail
    vxb_add(b, 0, -0.32f, 2.72f, rec_z1+0.4f, 0.32f, 3.55f, rec_z1+1.5f, 44,48,56, 0); // front sight post
    vxb_add(b, 1,  1.24f, 1.1f, -0.4f, 2.15f, 1.82f, 1.8f, 194,204,218, 0);
    vxb_add(b, 1,  1.95f, 0.95f, -0.6f, 2.35f, 1.98f, 0.4f, 38,42,50, 0); // knob cap
    if (top_mag) {
        vxb_add(b, 2, -1.16f, 2.72f, rec_z0+2.0f, 1.16f, 3.82f, rec_z1-2.4f, 198,154,62, 0);
    } else if (drum) {
        vxb_add(b, 2, -1.12f,-1.9f, 2.2f, 1.12f, 0.35f, rec_z1+bbl_len-2.0f, 62,70,82, 0);
    } else {
        vxb_add(b, 2, -0.78f,-8.8f, 0.4f, 0.78f,-0.8f, 2.8f, 58,66,78, 0);
        vxb_add(b, 2, -0.86f,-9.4f, 0.2f, 0.86f,-8.7f, 3.0f, ar,ag,ab, 0);
    }
}

static void build_shotgun(VxBuild *b, int wood_stock, int mag_fed, int short_bbl,
                          int rr, int rg, int rb, int ar, int ag, int ab)
{
    vxb_add(b, 0, -1.26f,-1.0f,-5.2f, 1.26f, 2.55f, 6.6f, rr,rg,rb, 0);
    vxb_add(b, 0, -1.30f, 0.4f,-1.2f, 1.30f, 1.75f, 2.8f, ar,ag,ab, 0);
    if (wood_stock) vxb_add(b, 0, -1.02f,-3.6f,-16.4f, 1.02f, 1.3f,-5.2f, 142,80,42, 2);
    else vxb_add(b, 0, -0.96f,-2.6f,-13.0f, 0.96f, 1.6f,-5.2f, 44,48,56, 0);
    vxb_add(b, 0, -0.86f,-4.8f,-5.8f, 0.86f,-0.8f,-2.8f, wood_stock ? 124 : 38, wood_stock ? 68 : 42, wood_stock ? 36 : 50, 3);
    float bl = short_bbl ? 17.6f : 25.4f;
    vxb_add(b, 0, -0.82f, 1.0f, 6.6f, 0.82f, 2.58f, bl, 64,72,84, 6);
    vxb_add(b, 0, -0.68f,-0.4f, 6.6f, 0.68f, 0.92f, bl-2.0f, 42,46,54, 0);
    vxb_add(b, 0, -0.78f, 2.55f,-3.6f, 0.78f, 2.96f, 5.6f, 38,42,50, 5);
    vxb_add(b, 1, -1.36f,-1.15f, 9.6f, 1.36f, 1.02f, short_bbl ? 15.2f : 18.2f, wood_stock ? 152 : 52, wood_stock ? 88 : 58, wood_stock ? 46 : 68, 2);
    if (mag_fed) vxb_add(b, 2, -0.92f,-8.4f, 0.8f, 0.92f,-0.8f, 4.4f, 56,64,74, 0);
    else vxb_add(b, 2, -0.58f,-1.5f, 0.2f, 0.58f,-0.95f, 3.2f, 224,48,44, 0);
}

static void build_lmg(VxBuild *b, int br, int bg, int bb, int ar, int ag, int ab, int negev)
{
    vxb_add(b, 0, -1.48f,-1.2f,-7.0f, 1.48f, 2.75f, 10.6f, br,bg,bb, 0);
    vxb_add(b, 0, -1.22f,-3.4f,-17.8f, 1.22f, 1.85f,-7.0f, 42,46,54, 0);
    vxb_add(b, 0, -0.92f,-5.5f,-6.2f, 0.92f,-0.8f,-2.8f, 38,42,50, 3);
    vxb_add(b, 0, -1.32f,-0.9f,10.6f, 1.32f, 2.25f,20.8f, 56,64,74, 6); // heavy shroud
    vxb_add(b, 0, -0.72f, 0.45f,20.8f, 0.72f, 1.72f,30.2f, 76,84,96, 0);
    vxb_add(b, 0, -0.98f, 0.25f,29.6f, 0.98f, 1.92f,32.0f, 38,42,50, 0);
    vxb_add(b, 0, -0.84f, 2.75f,-5.8f, 0.84f, 3.22f, 9.8f, 36,40,48, 5);
    // Bipod legs
    vxb_add(b, 0, -1.4f,-1.8f,13.0f, -0.95f,-0.9f,22.0f, 46,52,60, 0);
    vxb_add(b, 0,  0.95f,-1.8f,13.0f,  1.4f,-0.9f,22.0f, 46,52,60, 0);
    vxb_add(b, 1,  1.48f, 1.2f, 1.0f, 2.40f, 1.92f, 2.8f, 198,206,218, 0);
    // Huge box magazine + brass belt strip!
    vxb_add(b, 2, -2.1f,-6.8f, 0.4f, 2.1f,-1.0f, 6.8f, ar,ag,ab, 0);
    vxb_add(b, 2, -2.2f,-1.0f, 1.2f,-1.1f, 1.4f, 5.2f, negev ? 228 : 212, 184, 58, 0);
}

int gun_defs_b(int id, const VoxelBox **out_boxes, int *out_count,
               float *out_muzzle_y, float *out_muzzle_z, float *out_unit,
               float *out_oy, float *out_oz)
{
    if (id < WEAP_MAC10 || id > WEAP_NEGEV) return 0;
    sh_buf.n = 0; *out_unit = 0.020f;
    *out_muzzle_y = 0.024f; *out_oy = 0.088f; *out_oz = 0.015f;

    switch (id) {
    case WEAP_MAC10:   build_smg(&sh_buf, 54,58,66, 212,162,56, -4.6f, 5.6f, 5.2f, 0, 0, 0, 0); *out_muzzle_z = 0.24f; break;
    case WEAP_MP9:     build_smg(&sh_buf, 48,54,64, 46,198,236, -5.4f, 7.8f, 6.6f, 0, 0, 1, 0); *out_muzzle_z = 0.30f; break;
    case WEAP_MP7:     build_smg(&sh_buf, 62,70,82, 86,184,232, -6.2f, 8.6f, 5.8f, 0, 0, 1, 0); *out_muzzle_z = 0.30f; break;
    case WEAP_MP5SD:   build_smg(&sh_buf, 44,50,58, 56,194,204, -7.2f, 8.2f,13.6f, 1, 0, 1, 0); *out_muzzle_z = 0.44f; break;
    case WEAP_UMP45:   build_smg(&sh_buf, 58,64,74, 224,124,52, -7.2f, 9.8f, 6.4f, 0, 0, 1, 0); *out_muzzle_z = 0.34f; break;
    case WEAP_P90:     build_smg(&sh_buf, 50,56,66, 236,174,48, -9.8f, 9.6f, 3.6f, 0, 0, 0, 1); *out_oy = 0.098f; *out_oz = 0.11f; *out_muzzle_z = 0.26f; break;
    case WEAP_BIZON:   build_smg(&sh_buf, 60,68,78, 184,96,62,  -6.4f, 9.4f, 6.8f, 0, 1, 1, 0); *out_muzzle_z = 0.34f; break;
    case WEAP_NOVA:    build_shotgun(&sh_buf, 1, 0, 0, 62,68,78, 198,176,92); *out_muzzle_y = 0.036f; *out_muzzle_z = 0.52f; *out_oy = 0.082f; break;
    case WEAP_XM1014:  build_shotgun(&sh_buf, 0, 0, 0, 50,56,66, 218,176,62); *out_muzzle_y = 0.036f; *out_muzzle_z = 0.52f; *out_oy = 0.082f; break;
    case WEAP_MAG7:    build_shotgun(&sh_buf, 0, 1, 1, 56,64,74, 72,172,238); *out_muzzle_y = 0.036f; *out_muzzle_z = 0.36f; *out_oy = 0.082f; break;
    case WEAP_SAWEDOFF:build_shotgun(&sh_buf, 1, 0, 1, 66,62,58, 216,136,56); *out_muzzle_y = 0.036f; *out_muzzle_z = 0.36f; *out_oy = 0.082f; break;
    case WEAP_M249:    build_lmg(&sh_buf, 58,64,72, 66,84,58, 0);   *out_muzzle_z = 0.64f; *out_oy = 0.090f; break;
    case WEAP_NEGEV:   build_lmg(&sh_buf, 76,82,92, 162,126,64, 1); *out_muzzle_z = 0.64f; *out_oy = 0.090f; break;
    default: break;
    }
    *out_boxes = sh_buf.buf; *out_count = sh_buf.n;
    return 1;
}
