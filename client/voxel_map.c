#include "voxel_map.h"
#include "mc_jar.h"
#include "voxel_col.h"
#include "shader_water.h"
#include "shader_world.h"
#include "raylib.h"
#include "rlgl.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    float         *pos, *nrm, *uv;
    unsigned char *col;
    int            vcount, vcap;
} VmBuf;

static uint16_t *v_data = NULL;
static int       v_sx = 0, v_sy = 0, v_sz = 0;
static float     v_ox = 0, v_oy = 0, v_oz = 0, v_scale = 1.0f;
static Model     v_model = { 0 }, v_water_model = { 0 };
static Shader    v_def_sh = { 0 }, v_wdef_sh = { 0 };
static int       v_loaded = 0, v_has_water = 0;
static char      v_cur_code[32] = { 0 };

static inline uint16_t v_get(int x, int y, int z)
{
    if (x < 0 || y < 0 || z < 0 || x >= v_sx || y >= v_sy || z >= v_sz) return 0;
    return v_data[((size_t)y * (size_t)v_sz + (size_t)z) * (size_t)v_sx + (size_t)x];
}

static inline int is_water_id(uint16_t m) { const McBlockInfo *bi = m ? mc_jar_info(m) : NULL; return m && (m == MC_CORE_WATER_ID || (bi && bi->is_water)); }
static inline int is_water_at(int x, int y, int z) { return is_water_id(VCELL_MAT(v_get(x, y, z))); }

static inline int is_opaque(int x, int y, int z)
{
    uint16_t c = v_get(x, y, z), m = VCELL_MAT(c);
    if (m == 0 || VCELL_SHAPE(c) != VSHAPE_FULL) return 0;
    const McBlockInfo *bi = mc_jar_info(m);
    return bi && !bi->is_cutout;
}

static void vm_reserve(VmBuf *b, int add_v)
{
    if (b->vcount + add_v <= b->vcap) return;
    int nc = b->vcap ? b->vcap * 2 : 4096;
    while (nc < b->vcount + add_v) nc *= 2;
    b->pos = (float *)realloc(b->pos, (size_t)nc * 3 * sizeof(float));
    b->nrm = (float *)realloc(b->nrm, (size_t)nc * 3 * sizeof(float));
    b->uv  = (float *)realloc(b->uv,  (size_t)nc * 2 * sizeof(float));
    b->col = (unsigned char *)realloc(b->col, (size_t)nc * 4);
    b->vcap = nc;
}

static unsigned char ao_byte(int side1, int side2, int corner, float dir_shade, int is_glow)
{
    if (is_glow) return 255;
    int occ = (side1 && side2) ? 3 : (side1 + side2 + corner);
    static const float AOT[4] = { 1.00f, 0.80f, 0.64f, 0.48f };
    int v = (int)(255.0f * dir_shade * AOT[occ]);
    return (unsigned char)(v < 40 ? 40 : (v > 255 ? 255 : v));
}

static void emit_box_face(VmBuf *b, int x, int y, int z, int face, uint16_t id,
                          float bx0, float by0, float bz0, float bx1, float by1, float bz1, int use_ao)
{
    static const int FOFF[6][4][3] = {
        {{0,1,0},{0,1,1},{1,1,1},{1,1,0}}, {{0,0,1},{0,0,0},{1,0,0},{1,0,1}},
        {{0,1,1},{0,0,1},{1,0,1},{1,1,1}}, {{1,1,0},{1,0,0},{0,0,0},{0,1,0}},
        {{1,1,1},{1,0,1},{1,0,0},{1,1,0}}, {{0,1,0},{0,0,0},{0,0,1},{0,1,1}}
    };
    static const float NRM[6][3] = {{0,1,0},{0,-1,0},{0,0,1},{0,0,-1},{1,0,0},{-1,0,0}};
    static const float SHD[6] = { 1.00f, 0.62f, 0.90f, 0.90f, 0.82f, 0.82f };
    static const float QUV[4][2] = {{0,0},{0,1},{1,1},{1,0}};
    const McBlockInfo *bi = mc_jar_info(id);
    int is_glow = (bi && bi->is_glow);

    unsigned char ao[4];
    for (int i = 0; i < 4; i++) {
        if (!use_ao) { ao[i] = ao_byte(0, 0, 0, SHD[face], is_glow); continue; }
        int vx = FOFF[face][i][0] ? 1 : -1, vy = FOFF[face][i][1] ? 1 : -1, vz = FOFF[face][i][2] ? 1 : -1;
        int s1 = 0, s2 = 0, cr = 0;
        if (face == 0 || face == 1) {
            int ny = y + (face == 0 ? 1 : -1);
            s1 = is_opaque(x + vx, ny, z); s2 = is_opaque(x, ny, z + vz); cr = is_opaque(x + vx, ny, z + vz);
        } else if (face == 2 || face == 3) {
            int nz = z + (face == 2 ? 1 : -1);
            s1 = is_opaque(x + vx, y, nz); s2 = is_opaque(x, y + vy, nz); cr = is_opaque(x + vx, y + vy, nz);
        } else {
            int nx = x + (face == 4 ? 1 : -1);
            s1 = is_opaque(nx, y + vy, z); s2 = is_opaque(nx, y, z + vz); cr = is_opaque(nx, y + vy, z + vz);
        }
        ao[i] = ao_byte(s1, s2, cr, SHD[face], is_glow);
    }

    float pad_u = 0.0004f, pad_v = 0.0008f;
    float u0 = (float)(id % MC_ATL_COLS) / (float)MC_ATL_COLS + pad_u;
    float v0 = (float)(id / MC_ATL_COLS) / (float)MC_ATL_ROWS + pad_v;
    float uw = 1.0f / (float)MC_ATL_COLS - pad_u * 2.0f;
    float vw = 1.0f / (float)MC_ATL_ROWS - pad_v * 2.0f;
    vm_reserve(b, 6);
    static const int I0[6] = { 0, 1, 2, 0, 2, 3 }, I1[6] = { 1, 2, 3, 1, 3, 0 };
    const int *idx = (ao[0] + ao[2] > ao[1] + ao[3]) ? I0 : I1;
    for (int k = 0; k < 6; k++) {
        int q = idx[k], vi = b->vcount++;
        float fx = FOFF[face][q][0] ? bx1 : bx0, fy = FOFF[face][q][1] ? by1 : by0, fz = FOFF[face][q][2] ? bz1 : bz0;
        b->pos[vi * 3 + 0] = v_ox + ((float)x + fx) * v_scale;
        b->pos[vi * 3 + 1] = v_oy + ((float)y + fy) * v_scale;
        b->pos[vi * 3 + 2] = v_oz + ((float)z + fz) * v_scale;
        b->nrm[vi * 3 + 0] = NRM[face][0]; b->nrm[vi * 3 + 1] = NRM[face][1]; b->nrm[vi * 3 + 2] = NRM[face][2];
        b->uv[vi * 2 + 0]  = u0 + QUV[q][0] * uw; b->uv[vi * 2 + 1] = v0 + QUV[q][1] * vw;
        b->col[vi * 4 + 0] = ao[q]; b->col[vi * 4 + 1] = ao[q]; b->col[vi * 4 + 2] = ao[q]; b->col[vi * 4 + 3] = 255;
    }
}

static void emit_sub_box(VmBuf *b, int x, int y, int z, uint16_t id,
                         float x0, float y0, float z0, float x1, float y1, float z1)
{
    for (int f = 0; f < 6; f++) emit_box_face(b, x, y, z, f, id, x0, y0, z0, x1, y1, z1, 0);
}

static void emit_decor_cross(VmBuf *b, int x, int y, int z, uint16_t id)
{
    float pad_u = 0.0004f, pad_v = 0.0008f;
    float u0 = (float)(id % MC_ATL_COLS) / (float)MC_ATL_COLS + pad_u;
    float v0 = (float)(id / MC_ATL_COLS) / (float)MC_ATL_ROWS + pad_v;
    float uw = 1.0f / (float)MC_ATL_COLS - pad_u * 2.0f;
    float vw = 1.0f / (float)MC_ATL_ROWS - pad_v * 2.0f;
    static const float P[4][4][3] = {
        {{0.15f,1,0.15f},{0.15f,0,0.15f},{0.85f,0,0.85f},{0.85f,1,0.85f}},
        {{0.85f,1,0.85f},{0.85f,0,0.85f},{0.15f,0,0.15f},{0.15f,1,0.15f}},
        {{0.85f,1,0.15f},{0.85f,0,0.15f},{0.15f,0,0.85f},{0.15f,1,0.85f}},
        {{0.15f,1,0.85f},{0.15f,0,0.85f},{0.85f,0,0.15f},{0.85f,1,0.15f}}
    };
    static const float UV[4][2] = {{0,0},{0,1},{1,1},{1,0}};
    static const int I[6] = {0,1,2,0,2,3};
    vm_reserve(b, 24);
    for (int s = 0; s < 4; s++) {
        for (int k = 0; k < 6; k++) {
            int q = I[k], vi = b->vcount++;
            b->pos[vi*3+0] = v_ox + ((float)x + P[s][q][0]) * v_scale;
            b->pos[vi*3+1] = v_oy + ((float)y + P[s][q][1]) * v_scale;
            b->pos[vi*3+2] = v_oz + ((float)z + P[s][q][2]) * v_scale;
            b->nrm[vi*3+0] = 0; b->nrm[vi*3+1] = 1; b->nrm[vi*3+2] = 0;
            b->uv[vi*2+0]  = u0 + UV[q][0] * uw; b->uv[vi*2+1] = v0 + UV[q][1] * vw;
            b->col[vi*4+0] = 240; b->col[vi*4+1] = 240; b->col[vi*4+2] = 240; b->col[vi*4+3] = 255;
        }
    }
}

static Model upload_vmbuf(VmBuf *b, Shader sh, Shader *out_def)
{
    Mesh m = { 0 }; m.vertexCount = b->vcount; m.triangleCount = b->vcount / 3;
    m.vertices = b->pos; m.normals = b->nrm; m.texcoords = b->uv; m.colors = b->col;
    UploadMesh(&m, false);
    Model mdl = LoadModelFromMesh(m);
    *out_def = mdl.materials[0].shader;
    mdl.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = mc_jar_atlas();
    if (sh.id > 0) mdl.materials[0].shader = sh;
    return mdl;
}

static void build_mesh(void)
{
    mc_jar_init();
    VmBuf b = { 0 }, wb = { 0 };
    static const int FD[6][3] = { {0,1,0},{0,-1,0},{0,0,1},{0,0,-1},{1,0,0},{-1,0,0} };
    for (int y = 0; y < v_sy; y++) for (int z = 0; z < v_sz; z++) for (int x = 0; x < v_sx; x++) {
        uint16_t c = v_get(x, y, z), id = VCELL_MAT(c);
        if (id == 0) continue;
        if (is_water_id(id)) {
            float top = is_water_at(x, y + 1, z) ? 1.0f : 0.88f;
            for (int f = 0; f < 6; f++) {
                int nx = x + FD[f][0], ny = y + FD[f][1], nz = z + FD[f][2];
                if ((f != 1 || y > 0) && !is_water_at(nx, ny, nz) && !is_opaque(nx, ny, nz))
                    emit_box_face(&wb, x, y, z, f, id, 0, 0, 0, 1, top, 1, 0);
            }
            continue;
        }
        uint8_t sh = VCELL_SHAPE(c);
        if (sh == VSHAPE_DECOR) { emit_decor_cross(&b, x, y, z, id); continue; }
        if (sh >= VSHAPE_STAIR_N && sh <= VSHAPE_STAIR_W) {
            emit_sub_box(&b, x, y, z, id, 0, 0, 0, 1, 0.5f, 1);
            if (sh == VSHAPE_STAIR_N) emit_sub_box(&b, x, y, z, id, 0, 0.5f, 0, 1, 1, 0.5f);
            else if (sh == VSHAPE_STAIR_S) emit_sub_box(&b, x, y, z, id, 0, 0.5f, 0.5f, 1, 1, 1);
            else if (sh == VSHAPE_STAIR_E) emit_sub_box(&b, x, y, z, id, 0.5f, 0.5f, 0, 1, 1, 1);
            else emit_sub_box(&b, x, y, z, id, 0, 0.5f, 0, 0.5f, 1, 1);
            continue;
        }
        float x0 = (sh == VSHAPE_FENCE) ? 0.30f : 0.0f, x1 = (sh == VSHAPE_FENCE) ? 0.70f : 1.0f;
        float y0 = (sh == VSHAPE_SLAB_T) ? 0.50f : 0.0f;
        float y1 = (sh == VSHAPE_SLAB_B) ? 0.50f : (sh == VSHAPE_THIN ? 0.12f : 1.0f);
        int full = (sh == VSHAPE_FULL);
        for (int f = 0; f < 6; f++) {
            int nx = x + FD[f][0], ny = y + FD[f][1], nz = z + FD[f][2];
            if ((f != 1 || y > 0) && (!full || !is_opaque(nx, ny, nz)))
                emit_box_face(&b, x, y, z, f, id, x0, y0, x0, x1, y1, x1, full);
        }
    }
    v_model = upload_vmbuf(&b, shader_world_get(), &v_def_sh);
    v_loaded = 1;
    if (wb.vcount > 0) { v_water_model = upload_vmbuf(&wb, shader_water_get(), &v_wdef_sh); v_has_water = 1; }
}

static void free_model_only(void)
{
    if (v_has_water) { v_water_model.materials[0].shader = v_wdef_sh; UnloadModel(v_water_model); v_has_water = 0; }
    if (v_loaded) { v_model.materials[0].shader = v_def_sh; UnloadModel(v_model); v_loaded = 0; }
    if (v_data) { free(v_data); v_data = NULL; }
    v_sx = v_sy = v_sz = 0;
}

int voxel_map_load(const char *map_code)
{
    if (!map_code || !map_code[0]) return 0;
    if (v_loaded && !strcmp(v_cur_code, map_code)) return 1;
    free_model_only();
    mc_jar_init();

    const char *pf[3] = { "assets/maps/", "../assets/maps/", "../../assets/maps/" };
    char path[160]; FILE *fp = NULL;
    for (int i = 0; i < 3 && !fp; i++) { snprintf(path, sizeof path, "%s%s.omcv", pf[i], map_code); fp = fopen(path, "rb"); }
    if (!fp) return 0;

    char magic[4]; uint16_t sx, sy, sz; float ox, oy, oz, sc; uint32_t rle_n;
    if (fread(magic, 1, 4, fp) != 4 || (memcmp(magic, "OMCV", 4) != 0 && memcmp(magic, "OMC3", 4) != 0) ||
        fread(&sx, 2, 1, fp) != 1 || fread(&sy, 2, 1, fp) != 1 || fread(&sz, 2, 1, fp) != 1 ||
        fread(&ox, 4, 1, fp) != 1 || fread(&oy, 4, 1, fp) != 1 || fread(&oz, 4, 1, fp) != 1 ||
        fread(&sc, 4, 1, fp) != 1) { fclose(fp); return 0; }
    int is_v3 = (magic[3] == '3');
    uint16_t remap[MC_MAX_BLOCKS];
    for (int i = 0; i < MC_MAX_BLOCKS; i++) remap[i] = (uint16_t)i;
    if (is_v3) {
        uint16_t pal_n = 0;
        if (fread(&pal_n, 2, 1, fp) != 1) { fclose(fp); return 0; }
        for (uint16_t i = 0; i < pal_n; i++) {
            uint8_t len = 0; char bname[64];
            if (fread(&len, 1, 1, fp) != 1) { fclose(fp); return 0; }
            if (len >= sizeof bname) len = sizeof bname - 1;
            if (len > 0 && fread(bname, 1, len, fp) != len) { fclose(fp); return 0; }
            bname[len] = '\0';
            if (i + 1 < MC_MAX_BLOCKS) remap[i + 1] = (uint16_t)mc_jar_find_or_add(bname);
        }
    }
    if (fread(&rle_n, 4, 1, fp) != 1) { fclose(fp); return 0; }
    size_t total = (size_t)sx * (size_t)sy * (size_t)sz;
    if (total == 0 || total > 192u * 64u * 192u) { fclose(fp); return 0; }
    v_data = (uint16_t *)calloc(total, sizeof(uint16_t));
    for (uint32_t i = 0, pos = 0; i < rle_n && pos < total; i++) {
        uint16_t run = 0, cell = 0; uint8_t bid = 0;
        if (fread(&run, 2, 1, fp) != 1) break;
        if (is_v3) { if (fread(&cell, 2, 1, fp) != 1) break; uint16_t m = VCELL_MAT(cell); if (m > 0 && m < MC_MAX_BLOCKS) cell = VCELL_MAKE(remap[m], VCELL_SHAPE(cell)); }
        else { if (fread(&bid, 1, 1, fp) != 1) break; cell = VCELL_FROM_V2(bid); }
        if (pos + run > total) run = (uint16_t)(total - pos);
        if (VCELL_MAT(cell) > 0) for (uint16_t k = 0; k < run; k++) v_data[pos + k] = cell;
        pos += run;
    }
    fclose(fp);
    v_sx = sx; v_sy = sy; v_sz = sz; v_ox = ox; v_oy = oy; v_oz = oz; v_scale = sc > 0.1f ? sc : 1.0f;
    snprintf(v_cur_code, sizeof v_cur_code, "%s", map_code);
    build_mesh();
    return 1;
}

void voxel_map_load_mem(int sx, int sy, int sz, float ox, float oy, float oz, float sc, const uint16_t *data)
{
    free_model_only();
    size_t total = (size_t)sx * (size_t)sy * (size_t)sz;
    if (!data || total == 0 || total > 192u * 64u * 192u) return;
    v_data = (uint16_t *)malloc(total * sizeof(uint16_t));
    if (!v_data) return;
    memcpy(v_data, data, total * sizeof(uint16_t));
    v_sx = sx; v_sy = sy; v_sz = sz; v_ox = ox; v_oy = oy; v_oz = oz; v_scale = sc > 0.1f ? sc : 1.0f;
    build_mesh();
}
int  voxel_map_is_loaded(void) { return v_loaded; }
void voxel_map_draw_shadow(void)
{
    if (!v_loaded) return;
    Shader prev = v_model.materials[0].shader;
    v_model.materials[0].shader = v_def_sh; v_model.materials[0].maps[MATERIAL_MAP_METALNESS].texture = (Texture2D){ 0 };
    DrawModel(v_model, (Vector3){ 0, 0, 0 }, 1.0f, WHITE);
    v_model.materials[0].shader = prev;
}
void voxel_map_draw(int quality)
{
    (void)quality; if (!v_loaded) return;
    v_model.materials[0].maps[MATERIAL_MAP_METALNESS].texture = shader_world_shadow_tex();
    DrawModel(v_model, (Vector3){ 0, 0, 0 }, 1.0f, WHITE);
    if (v_has_water) {
        rlDrawRenderBatchActive(); rlDisableBackfaceCulling(); BeginBlendMode(BLEND_ALPHA);
        DrawModel(v_water_model, (Vector3){ 0, 0, 0 }, 1.0f, WHITE);
        EndBlendMode(); rlDrawRenderBatchActive(); rlEnableBackfaceCulling();
    }
}
void voxel_map_shutdown(void) { free_model_only(); mc_jar_shutdown(); v_cur_code[0] = '\0'; }
