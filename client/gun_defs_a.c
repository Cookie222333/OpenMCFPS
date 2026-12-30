#include "gun_defs.h"
#include "weapons.h"

// High-detail Knife (0), all 10 CS2 Pistols (1..10), and Redstone C4 (35).
static const VoxelBox KNIFE_VX[] = {
    VX(0, -0.60f,-0.98f,-6.0f,  0.60f, 0.98f, 0.2f,  40,46,54),
    VXM(0,-0.72f,-0.78f,-5.6f,  0.72f, 0.78f,-0.3f,  58,64,74, 7),  // serrated grip scales!
    VX(0, -0.78f,-0.22f,-4.9f,  0.78f, 0.22f,-0.9f,  52,202,242),   // cyan inlay
    VX(0, -0.84f,-0.55f,-4.5f,  0.84f,-0.25f,-3.9f, 200,210,224),   // pivot torx screw 1
    VX(0, -0.84f, 0.25f,-1.8f,  0.84f, 0.55f,-1.2f, 200,210,224),   // pivot torx screw 2
    VX(0, -0.58f,-1.28f,-6.7f,  0.58f, 0.88f,-5.8f,  30,34,42),     // pommel
    VX(0, -0.80f,-0.50f,-6.4f,  0.80f,-0.06f,-5.9f, 212,222,234),   // lanyard ring
    VX(0, -0.92f,-1.68f,-0.1f,  0.92f, 1.56f, 0.96f, 80,88,100),    // crossguard
    VX(0, -1.04f,-0.46f,-0.38f, 1.04f, 0.46f, 0.46f,220,230,242),   // bolster cap
    VX(0, -0.26f,-0.28f, 0.96f, 0.26f, 1.18f, 6.8f, 184,196,210),   // main blade
    VX(0, -0.30f, 0.72f, 1.1f,  0.30f, 1.24f, 4.0f, 146,158,172),   // spine jimping block
    VX(0, -0.20f,-0.10f, 6.8f,  0.20f, 0.98f, 9.4f, 200,212,226),
    VX(0, -0.14f, 0.08f, 9.4f,  0.14f, 0.76f,11.2f, 218,228,242),
    VX(0, -0.07f, 0.26f,11.2f,  0.07f, 0.58f,12.6f, 236,244,255),
    VX(0, -0.34f, 0.30f, 1.4f,  0.34f, 0.68f, 6.4f,  92,104,118),   // deep fuller groove
    VXM(0,-0.10f,-0.72f, 0.96f, 0.10f,-0.26f, 9.2f, 245,250,255, 4),// razor edge glint
    VXM(0,-0.07f,-0.36f, 9.2f,  0.07f, 0.14f,11.8f, 248,252,255, 4)
};

static const VoxelBox C4_VX[] = {
    VX(0, -3.6f,-2.2f,-1.8f,  3.6f, 2.2f, 2.6f, 198,46,42),
    VX(0, -3.7f,-0.7f,-1.9f,  3.7f, 0.7f, 2.7f, 238,238,242),
    VX(0, -3.8f,-2.35f,-1.0f,-2.7f, 2.35f, 2.75f, 34,38,44),
    VX(0,  2.7f,-2.35f,-1.0f, 3.8f, 2.35f, 2.75f, 34,38,44),
    VX(0, -2.5f, 2.2f,-1.4f,  2.5f, 2.75f, 2.2f,  46,52,60),
    VX(0, -2.1f, 2.75f, 0.4f, 2.1f, 2.98f, 1.9f,  22,34,26),
    VXM(0,-1.7f, 2.92f, 0.7f, 1.7f, 3.06f, 1.6f,  80,255,112, 4),
    VX(0, -1.9f, 2.75f,-1.2f, 1.9f, 2.96f, 0.1f,  64,70,80),
    VXM(0,-1.4f, 2.96f,-1.0f,-0.7f, 3.12f,-0.4f, 224,230,238, 0),
    VXM(0,-0.3f, 2.96f,-1.0f, 0.4f, 3.12f,-0.4f, 224,230,238, 0),
    VXM(0, 0.8f, 2.96f,-1.0f, 1.5f, 3.12f,-0.4f, 224,230,238, 0),
    VXM(1,-0.5f, 2.75f, 1.8f, 0.5f, 3.55f, 2.5f, 255,48,42, 4)
};

static VxBuild pv_buf;

static void build_pistol_single(VxBuild *b, float ox, int slide_r, int slide_g, int slide_b,
                                int grip_r, int grip_g, int grip_b, float len, float h,
                                int silenced, int ext_mag, int accent_r, int accent_g, int accent_b)
{
    vxb_add(b, 0, ox-0.82f,-4.6f,-4.6f, ox+0.82f, 0.2f,-1.4f, grip_r,grip_g,grip_b, 3);
    vxb_add(b, 0, ox-0.90f,-4.0f,-4.3f, ox+0.90f,-0.4f,-1.7f, grip_r-12,grip_g-12,grip_b-10, 7); // textured grip panel
    vxb_add(b, 0, ox-0.88f,-0.3f,-4.8f, ox+0.88f, 0.95f, len,  48,54,64, 0);
    vxb_add(b, 0, ox-0.72f,-0.55f, 2.2f, ox+0.72f,-0.20f, len-0.8f, 34,38,46, 5); // lower accessory rail
    vxb_add(b, 0, ox-0.32f,-2.15f,-1.4f, ox+0.32f,-1.75f, 2.0f, 38,42,50, 0);     // trigger guard
    vxb_add(b, 0, ox-0.32f,-1.95f, 1.4f, ox+0.32f,-0.3f,  2.0f, 38,42,50, 0);
    vxb_add(b, 0, ox-0.16f,-1.48f,-0.4f, ox+0.16f,-0.3f,  0.2f, 192,200,212, 0);  // steel trigger blade
    vxb_add(b, 0, ox-1.02f, 0.25f,-1.8f, ox+1.02f, 0.65f, 0.2f, 178,186,198, 0);  // slide stop & takedown pins
    vxb_add(b, 0, ox-0.28f, 0.62f,-5.4f, ox+0.28f, 1.80f,-4.6f, 168,176,188, 0);  // external hammer spur
    vxb_add(b, 0, ox-0.52f, 1.05f,-2.0f, ox+0.52f, 2.0f, len+1.6f, 182,190,202, 0);
    // Slide (Bone 1) + real front/rear serrations + ejection port + iron sights
    vxb_add(b, 1, ox-0.94f, 0.82f,-4.9f, ox+0.94f, 2.60f+h, len+0.2f, slide_r,slide_g,slide_b, 0);
    vxb_add(b, 1, ox-1.00f, 0.96f,-4.4f, ox+1.00f, 2.42f+h,-2.1f, slide_r-22,slide_g-22,slide_b-20, 7);
    vxb_add(b, 1, ox-1.00f, 0.96f, len-2.8f, ox+1.00f, 2.38f+h, len-0.6f, slide_r-22,slide_g-22,slide_b-20, 7);
    vxb_add(b, 1, ox+0.55f, 1.82f+h,-1.2f, ox+1.00f, 2.55f+h, 1.6f, 28,32,38, 0); // ejection port cutout
    vxb_add(b, 1, ox-0.68f, 2.60f+h,-2.6f, ox+0.68f, 2.86f+h, 0.1f, 34,38,46, 0); // optic plate
    vxb_add(b, 1, ox-0.22f, 2.60f+h, len-1.1f, ox+0.22f, 3.05f+h, len-0.3f, 240,248,255, 4); // fiber front sight
    if (silenced) {
        vxb_add(b, 0, ox-0.86f, 0.90f, len+0.2f, ox+0.86f, 2.62f, len+9.8f, 36,42,50, 6);
        vxb_add(b, 0, ox-0.94f, 0.84f, len+0.4f, ox+0.94f, 2.68f, len+2.0f, 52,58,68, 7);
        vxb_add(b, 0, ox-0.90f, 1.50f, len+2.4f, ox+0.90f, 1.88f, len+7.8f, accent_r,accent_g,accent_b, 0);
    }
    // Magazine (Bone 2)
    float mb = ext_mag ? -7.8f : -5.1f;
    vxb_add(b, 2, ox-0.66f, mb,-4.2f, ox+0.66f,-0.5f,-1.8f, 88,96,108, 0);
    vxb_add(b, 2, ox-0.84f, mb-0.45f,-4.4f, ox+0.84f, mb+0.1f,-1.6f, accent_r,accent_g,accent_b, 0);
}

int gun_defs_a(int id, const VoxelBox **out_boxes, int *out_count,
               float *out_muzzle_y, float *out_muzzle_z, float *out_unit,
               float *out_oy, float *out_oz)
{
    if (id == WEAP_KNIFE) {
        *out_boxes = KNIFE_VX; *out_count = (int)(sizeof(KNIFE_VX)/sizeof(VoxelBox));
        *out_muzzle_y = 0.0f; *out_muzzle_z = 0.25f; *out_unit = 0.022f; *out_oy = 0; *out_oz = 0;
        return 1;
    }
    if (id == WEAP_C4) {
        *out_boxes = C4_VX; *out_count = (int)(sizeof(C4_VX)/sizeof(VoxelBox));
        *out_muzzle_y = 0.0f; *out_muzzle_z = 0.0f; *out_unit = 0.024f; *out_oy = 0; *out_oz = 0;
        return 1;
    }
    if (id < WEAP_GLOCK || id > WEAP_R8) return 0;

    pv_buf.n = 0;
    *out_unit = 0.020f;
    *out_muzzle_y = 0.030f;
    *out_oy = 0.072f; *out_oz = -0.020f;

    switch (id) {
    case WEAP_GLOCK:
        build_pistol_single(&pv_buf, 0, 74,82,94, 42,46,54, 6.2f, 0.0f, 0, 0, 56,64,74);
        *out_muzzle_z = 0.16f; break;
    case WEAP_USPS:
        build_pistol_single(&pv_buf, 0, 68,78,92, 40,44,52, 5.8f, 0.0f, 1, 0, 54,192,226);
        *out_muzzle_z = 0.32f; break;
    case WEAP_P2000:
        build_pistol_single(&pv_buf, 0, 102,110,122, 46,50,58, 6.0f, 0.1f, 0, 0, 64,162,228);
        *out_muzzle_z = 0.16f; break;
    case WEAP_DUALIES:
        // Twin Berettas side-by-side!
        build_pistol_single(&pv_buf, -3.4f, 152,162,176, 62,48,38, 6.8f, 0.0f, 0, 0, 198,162,64);
        build_pistol_single(&pv_buf,  3.4f, 152,162,176, 62,48,38, 6.8f, 0.0f, 0, 0, 198,162,64);
        *out_muzzle_z = 0.18f; break;
    case WEAP_P250:
        build_pistol_single(&pv_buf, 0, 118,110,96, 44,44,48, 5.6f, 0.0f, 0, 0, 212,164,62);
        *out_muzzle_z = 0.15f; break;
    case WEAP_FIVESEVEN:
        build_pistol_single(&pv_buf, 0, 88,96,108, 68,76,88, 6.8f, 0.0f, 0, 0, 68,186,246);
        *out_muzzle_z = 0.18f; break;
    case WEAP_TEC9:
        build_pistol_single(&pv_buf, 0, 58,64,74, 42,46,52, 7.6f, 0.3f, 0, 1, 224,144,48);
        vxb_add(&pv_buf, 0, -0.7f, 0.9f, 7.6f, 0.7f, 2.3f, 11.4f, 44,48,56, 6);
        *out_muzzle_z = 0.24f; *out_oy = 0.078f; break;
    case WEAP_CZ75:
        build_pistol_single(&pv_buf, 0, 70,76,86, 98,64,42, 6.2f, 0.0f, 0, 0, 218,86,62);
        vxb_add(&pv_buf, 0, -0.78f,-3.6f, 3.0f, 0.78f,-0.3f, 4.8f, 48,54,62, 0);
        *out_muzzle_z = 0.17f; break;
    case WEAP_DEAGLE:
        build_pistol_single(&pv_buf, 0, 194,204,218, 124,72,40, 10.6f, 0.55f, 0, 0, 174,184,198);
        vxb_add(&pv_buf, 0, -1.04f, 1.3f, 6.4f, 1.04f, 2.3f, 9.8f, 64,70,80, 0);
        *out_muzzle_y = 0.040f; *out_muzzle_z = 0.25f; *out_oy = 0.083f; break;
    case WEAP_R8:
        // Heavy tactical revolver with rotating cylinder drum & long vented barrel!
        vxb_add(&pv_buf, 0, -0.96f,-4.8f,-4.8f, 0.96f, 0.4f,-1.4f, 128,74,40, 2);
        vxb_add(&pv_buf, 0, -1.02f, 0.2f,-3.8f, 1.02f, 3.1f, 3.2f, 168,176,190, 0);
        vxb_add(&pv_buf, 0, -0.78f, 0.8f, 3.2f, 0.78f, 2.95f,12.2f, 186,196,210, 0);
        vxb_add(&pv_buf, 0, -0.58f, 0.2f, 3.2f, 0.58f, 0.85f,11.6f, 70,76,88, 0);
        vxb_add(&pv_buf, 1, -1.42f, 0.6f,-1.2f, 1.42f, 2.7f, 2.0f, 92,100,114, 0); // cylinder drum!
        vxb_add(&pv_buf, 0, -0.35f, 2.5f,-5.0f, 0.35f, 3.4f,-3.8f, 52,58,68, 0);
        *out_muzzle_y = 0.042f; *out_muzzle_z = 0.26f; *out_oy = 0.082f; *out_oz = 0.01f; break;
    default: break;
    }
    *out_boxes = pv_buf.buf; *out_count = pv_buf.n;
    return 1;
}
