#include "voxel_mesh.h"

#include <stdlib.h>
#include <string.h>
#include "shader_world.h"

typedef struct {
    float         *pos;
    float         *nrm;
    float         *uv;
    unsigned char *col;
    int            vc, cap;
} VBuf;

static Texture2D gun_atlas;
static int       atlas_ready = 0;

static uint32_t h_u(int x, int y, uint32_t s)
{
    uint32_t h = (uint32_t)(x * 374761393 + y * 668265263) ^ s;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static unsigned char clamp_u8(int v) { return (unsigned char)(v < 0 ? 0 : (v > 255 ? 255 : v)); }

// Procedural 512x512 (or 256/128 on Med/Low) 4-quadrant firearm surface atlas:
// Q0 (0..0.5, 0..0.5): brushed CNC gunmetal + micro wear streaks
// Q1 (0.5..1, 0..0.5): fine walnut wood grain rings
// Q2 (0..0.5, 0.5..1): diamond tactical grip knurling
// Q3 (0.5..1, 0.5..1): crisp machined rail micro-striations
void vm_atlas_init(int quality)
{
    vm_atlas_shutdown();
    int S = (quality <= 0) ? 256 : (quality == 1 ? 512 : (quality == 2 ? 512 : 1024));
    int H = S / 2;
    Image img = GenImageColor(S, S, WHITE);
    Color *pix = (Color *)img.data;
    for (int y = 0; y < S; y++) {
        for (int x = 0; x < S; x++) {
            int qx = x >= H, qy = y >= H;
            int lx = x % H, ly = y % H;
            int v = 236;
            if (!qx && !qy) {
                // Brushed steel horizontal grain + subtle CNC machining polish
                int streak = (int)(h_u(lx / 14, ly, 101u) % 27u) - 13;
                int speck  = (int)(h_u(lx, ly, 211u) % 13u) - 6;
                v = 234 + streak + speck;
                if (lx < 4 || ly < 4 || lx >= H - 4 || ly >= H - 4) v += 14; // edge wear bevel sheen!
            } else if (qx && !qy) {
                // Rich layered walnut wood grain
                int ring = (int)(h_u(lx / 20, ly / 3, 307u) % 39u) - 19;
                int fiber = (int)(h_u(lx / 6, ly, 409u) % 17u) - 8;
                v = 228 + ring + fiber;
            } else if (!qx && qy) {
                // Diamond grip knurling
                int d1 = (lx + ly) % 8, d2 = (lx - ly + S) % 8;
                v = (d1 == 0 || d2 == 0) ? 172 : ((d1 == 4 || d2 == 4) ? 248 : 216);
            } else {
                // Machined rail / heatshield micro texture
                int slot = (ly % 10 < 2) ? -34 : 0;
                int n = (int)(h_u(lx, ly, 503u) % 13u) - 6;
                v = 236 + slot + n;
            }
            unsigned char u = clamp_u8(v);
            pix[y * S + x] = (Color){ u, u, u, 255 };
        }
    }
    gun_atlas = LoadTextureFromImage(img);
    GenTextureMipmaps(&gun_atlas);
    SetTextureFilter(gun_atlas, TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(gun_atlas, TEXTURE_WRAP_CLAMP);
    UnloadImage(img);
    atlas_ready = 1;
}

void vm_atlas_shutdown(void) { if (atlas_ready) { UnloadTexture(gun_atlas); atlas_ready = 0; } }
Texture2D vm_atlas_tex(void) { return gun_atlas; }

static void vb_reserve(VBuf *b, int add)
{
    if (b->vc + add <= b->cap) return;
    int nc = b->cap ? b->cap * 2 : 1024;
    while (nc < b->vc + add) nc *= 2;
    b->pos = (float *)realloc(b->pos, (size_t)nc * 3 * sizeof(float));
    b->nrm = (float *)realloc(b->nrm, (size_t)nc * 3 * sizeof(float));
    b->uv  = (float *)realloc(b->uv,  (size_t)nc * 2 * sizeof(float));
    b->col = (unsigned char *)realloc(b->col, (size_t)nc * 4);
    b->cap = nc;
}

static void emit_quad(VBuf *b, Vector3 p0, Vector3 p1, Vector3 p2, Vector3 p3,
                      Vector3 n, uint8_t r, uint8_t g, uint8_t bl, float shade, int top_hi, int detail, int idx)
{
    vb_reserve(b, 6);
    float u0 = (detail == 2 || detail == 5 || detail == 6) ? 0.51f : 0.01f;
    float v0 = (detail == 3 || detail == 5 || detail == 6) ? 0.51f : 0.01f;
    float u1 = u0 + 0.48f, v1 = v0 + 0.48f;
    int j = ((idx * 37) % 9) - 4;
    uint8_t cr = clamp_u8((int)(r * shade) + j), cg = clamp_u8((int)(g * shade) + j), cb = clamp_u8((int)(bl * shade) + j);
    int hi = top_hi ? 12 : 0;

    Vector3 vs[6] = { p0, p1, p2, p0, p2, p3 };
    float   us[6] = { u0, u0, u1, u0, u1, u1 };
    float   vt[6] = { v0, v1, v1, v0, v1, v0 };
    int boosts[6] = { hi, -6, -6, hi, -6, hi };
    for (int i = 0; i < 6; i++) {
        int vi = b->vc++;
        b->pos[vi * 3 + 0] = vs[i].x; b->pos[vi * 3 + 1] = vs[i].y; b->pos[vi * 3 + 2] = vs[i].z;
        b->nrm[vi * 3 + 0] = n.x;     b->nrm[vi * 3 + 1] = n.y;     b->nrm[vi * 3 + 2] = n.z;
        b->uv[vi * 2 + 0] = us[i];    b->uv[vi * 2 + 1] = vt[i];
        b->col[vi * 4 + 0] = clamp_u8(cr + boosts[i]);
        b->col[vi * 4 + 1] = clamp_u8(cg + boosts[i]);
        b->col[vi * 4 + 2] = clamp_u8(cb + boosts[i]);
        b->col[vi * 4 + 3] = 255;
    }
}

static void emit_box(VBuf *b, float x0, float y0, float z0, float x1, float y1, float z1,
                     uint8_t r, uint8_t g, uint8_t bl, uint8_t d, int idx)
{
    int em = (d == 4);
    float syp = em ? 1.12f : 1.06f, syn = em ? 1.0f : 0.62f;
    float szp = em ? 1.08f : 0.94f, szn = em ? 1.02f : 0.78f;
    float sxp = em ? 1.08f : 0.90f, sxn = em ? 1.02f : 0.82f;
    emit_quad(b, (Vector3){x0,y1,z0},(Vector3){x0,y1,z1},(Vector3){x1,y1,z1},(Vector3){x1,y1,z0}, (Vector3){0,1,0},  r,g,bl, syp, 1, d, idx);
    emit_quad(b, (Vector3){x0,y0,z1},(Vector3){x0,y0,z0},(Vector3){x1,y0,z0},(Vector3){x1,y0,z1}, (Vector3){0,-1,0}, r,g,bl, syn, 0, d, idx);
    emit_quad(b, (Vector3){x0,y1,z1},(Vector3){x0,y0,z1},(Vector3){x1,y0,z1},(Vector3){x1,y1,z1}, (Vector3){0,0,1},  r,g,bl, szp, 1, d, idx);
    emit_quad(b, (Vector3){x1,y1,z0},(Vector3){x1,y0,z0},(Vector3){x0,y0,z0},(Vector3){x0,y1,z0}, (Vector3){0,0,-1}, r,g,bl, szn, 1, d, idx);
    emit_quad(b, (Vector3){x1,y1,z1},(Vector3){x1,y0,z1},(Vector3){x1,y0,z0},(Vector3){x1,y1,z0}, (Vector3){1,0,0},  r,g,bl, sxp, 1, d, idx);
    emit_quad(b, (Vector3){x0,y1,z0},(Vector3){x0,y0,z0},(Vector3){x0,y0,z1},(Vector3){x0,y1,z1}, (Vector3){-1,0,0}, r,g,bl, sxn, 1, d, idx);
}

void vm_bake(VoxelWeapon *out, const VoxelBox *boxes, int count, float u)
{
    if (!atlas_ready) vm_atlas_init(2);
    memset(out, 0, sizeof *out);
    VBuf bufs[VM_MAX_BONES]; memset(bufs, 0, sizeof bufs);

    for (int i = 0; i < count; i++) {
        const VoxelBox *v = &boxes[i]; int bn = v->bone < VM_MAX_BONES ? v->bone : 0;
        emit_box(&bufs[bn], v->x0*u, v->y0*u, v->z0*u, v->x1*u, v->y1*u, v->z1*u, v->r, v->g, v->b, v->detail, i);
        if (v->detail == 5 && (v->z1 - v->z0) > 1.8f) {
            // Ultra-dense machined Picatinny rail teeth
            for (float zz = v->z0 + 0.25f; zz < v->z1 - 0.32f; zz += 0.62f)
                emit_box(&bufs[bn], (v->x0-0.08f)*u, v->y1*u, zz*u, (v->x1+0.08f)*u, (v->y1+0.34f)*u, (zz+0.34f)*u,
                         clamp_u8(v->r+16), clamp_u8(v->g+18), clamp_u8(v->b+22), 5, i + 7);
        }
        if (v->detail == 6 && (v->z1 - v->z0) > 3.2f) {
            // Dense ventilated heatshield ribs & side cooling cutouts
            float my = (v->y0 + v->y1) * 0.5f;
            for (float zz = v->z0 + 0.7f; zz < v->z1 - 0.9f; zz += 1.45f) {
                emit_box(&bufs[bn], (v->x0-0.08f)*u, (my-0.38f)*u, zz*u, (v->x1+0.08f)*u, (my+0.38f)*u, (zz+0.80f)*u,
                         20, 24, 30, 0, i + 11);
                emit_box(&bufs[bn], (v->x0-0.05f)*u, (v->y1-0.14f)*u, zz*u, (v->x1+0.05f)*u, (v->y1+0.12f)*u, (zz+0.35f)*u,
                         clamp_u8(v->r+20), clamp_u8(v->g+20), clamp_u8(v->b+22), 0, i + 17);
            }
        }
        if (v->detail == 7 && (v->z1 - v->z0) > 1.2f) {
            // Real 3D cocking serrations on slides / grips!
            for (float zz = v->z0 + 0.25f; zz < v->z1 - 0.25f; zz += 0.58f)
                emit_box(&bufs[bn], (v->x0-0.09f)*u, (v->y0+0.16f)*u, zz*u, (v->x1+0.09f)*u, (v->y1-0.16f)*u, (zz+0.26f)*u,
                         clamp_u8(v->r-18), clamp_u8(v->g-18), clamp_u8(v->b-16), 0, i + 23);
        }
    }

    Shader gsh = shader_gun_get();
    for (int bn = 0; bn < VM_MAX_BONES; bn++) {
        if (!bufs[bn].vc) continue;
        Mesh m = { 0 };
        m.vertexCount = bufs[bn].vc; m.triangleCount = bufs[bn].vc / 3;
        m.vertices = bufs[bn].pos; m.normals = bufs[bn].nrm; m.texcoords = bufs[bn].uv; m.colors = bufs[bn].col;
        UploadMesh(&m, false);
        out->models[bn] = LoadModelFromMesh(m);
        out->models[bn].materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = gun_atlas;
        if (gsh.id > 0) out->models[bn].materials[0].shader = gsh;
        out->valid[bn] = 1;
    }
}

void vm_free(VoxelWeapon *vw)
{
    for (int bn = 0; bn < VM_MAX_BONES; bn++) if (vw->valid[bn]) { UnloadModel(vw->models[bn]); vw->valid[bn] = 0; }
}
