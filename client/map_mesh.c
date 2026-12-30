#include "map_mesh.h"

#include <stdlib.h>
#include <string.h>
#include "raylib.h"
#include "map_props.h"
#include "map_skyline.h"
#include "shader_world.h"
#include "textures.h"
#include "voxel_map.h"

typedef struct {
    float         *pos;
    float         *nrm;
    float         *uv;
    unsigned char *col;
    int            vcount, vcap;
} MeshBuf;

static Model mat_models[TEX_COUNT];
static int   mat_valid[TEX_COUNT];
static int   built_map_idx = -1, built_w = 0, built_h = 0, built_tex_gen = -1;

static void mb_reserve(MeshBuf *b, int add_v)
{
    if (b->vcount + add_v <= b->vcap) return;
    int nc = b->vcap ? b->vcap * 2 : 1024;
    while (nc < b->vcount + add_v) nc *= 2;
    b->pos = (float *)realloc(b->pos, (size_t)nc * 3 * sizeof(float));
    b->nrm = (float *)realloc(b->nrm, (size_t)nc * 3 * sizeof(float));
    b->uv  = (float *)realloc(b->uv,  (size_t)nc * 2 * sizeof(float));
    b->col = (unsigned char *)realloc(b->col, (size_t)nc * 4);
    b->vcap = nc;
}

static void mb_quad(MeshBuf *b, Vector3 p0, Vector3 p1, Vector3 p2, Vector3 p3,
                    Vector3 n, float u1, float v1, uint8_t c0, uint8_t c1, uint8_t c2, uint8_t c3)
{
    mb_reserve(b, 6);
    Vector3 vs[6] = { p0, p1, p2, p0, p2, p3 };
    float   us[6] = { 0, 0, u1, 0, u1, u1 };
    float   vt[6] = { 0, v1, v1, 0, v1, 0 };
    uint8_t cs[6] = { c0, c1, c2, c0, c2, c3 };
    for (int i = 0; i < 6; i++) {
        int vi = b->vcount++;
        b->pos[vi * 3 + 0] = vs[i].x; b->pos[vi * 3 + 1] = vs[i].y; b->pos[vi * 3 + 2] = vs[i].z;
        b->nrm[vi * 3 + 0] = n.x;     b->nrm[vi * 3 + 1] = n.y;     b->nrm[vi * 3 + 2] = n.z;
        b->uv[vi * 2 + 0] = us[i];    b->uv[vi * 2 + 1] = vt[i];
        b->col[vi * 4 + 0] = cs[i];   b->col[vi * 4 + 1] = cs[i];
        b->col[vi * 4 + 2] = cs[i];   b->col[vi * 4 + 3] = 255;
    }
}

static int neighbor_covers(const Map *m, int gx, int gz, float y0, float y1)
{
    if (gx < 0 || gz < 0 || gx >= m->w || gz >= m->h) return 1;
    MapCell c = m->cells[gz][gx];
    float low = (float)c.low_dm * 0.1f;
    float cbot = (float)c.ceil_bot_dm * 0.1f, ctop = (float)c.ceil_top_dm * 0.1f;
    if (low >= y1 - 0.01f && y0 >= 0.0f) return 1;
    if (ctop > cbot && cbot <= y0 + 0.01f && ctop >= y1 - 0.01f) return 1;
    return 0;
}

static void emit_slab(MeshBuf *b, const Map *m, int gx, int gz, float y0, float y1)
{
    float x0 = (float)gx * MAP_CELL_SIZE, x1 = x0 + MAP_CELL_SIZE;
    float z0 = (float)gz * MAP_CELL_SIZE, z1 = z0 + MAP_CELL_SIZE;
    float vh = (y1 - y0) * 0.5f;
    uint8_t bot_ao = (y0 <= 0.05f) ? 185 : 218;

    mb_quad(b, (Vector3){x0,y1,z0},(Vector3){x0,y1,z1},(Vector3){x1,y1,z1},(Vector3){x1,y1,z0},
            (Vector3){0,1,0}, 1, 1, 255,255,255,255);
    if (y0 > 0.05f)
        mb_quad(b, (Vector3){x0,y0,z1},(Vector3){x0,y0,z0},(Vector3){x1,y0,z0},(Vector3){x1,y0,z1},
                (Vector3){0,-1,0}, 1, 1, 195,195,195,195);
    if (!neighbor_covers(m, gx, gz + 1, y0, y1))
        mb_quad(b, (Vector3){x0,y1,z1},(Vector3){x0,y0,z1},(Vector3){x1,y0,z1},(Vector3){x1,y1,z1},
                (Vector3){0,0,1}, 1, vh, 248,bot_ao,bot_ao,248);
    if (!neighbor_covers(m, gx, gz - 1, y0, y1))
        mb_quad(b, (Vector3){x1,y1,z0},(Vector3){x1,y0,z0},(Vector3){x0,y0,z0},(Vector3){x0,y1,z0},
                (Vector3){0,0,-1}, 1, vh, 248,bot_ao,bot_ao,248);
    if (!neighbor_covers(m, gx + 1, gz, y0, y1))
        mb_quad(b, (Vector3){x1,y1,z1},(Vector3){x1,y0,z1},(Vector3){x1,y0,z0},(Vector3){x1,y1,z0},
                (Vector3){1,0,0}, 1, vh, 244,bot_ao,bot_ao,244);
    if (!neighbor_covers(m, gx - 1, gz, y0, y1))
        mb_quad(b, (Vector3){x0,y1,z0},(Vector3){x0,y0,z0},(Vector3){x0,y0,z1},(Vector3){x0,y1,z1},
                (Vector3){-1,0,0}, 1, vh, 244,bot_ao,bot_ao,244);
}

static uint8_t floor_ao(const Map *m, int vx, int vz)
{
    int occ = 0;
    for (int dz = -1; dz <= 0; dz++)
        for (int dx = -1; dx <= 0; dx++)
            if (map_low_h(m, vx + dx, vz + dz) > 0.2f) occ++;
    return (uint8_t)(252 - occ * 26);
}

void map_mesh_shutdown(void)
{
    voxel_map_shutdown();
    for (int i = 0; i < TEX_COUNT; i++) if (mat_valid[i]) { UnloadModel(mat_models[i]); mat_valid[i] = 0; }
    built_map_idx = -1;
}

void map_mesh_build(const Map *m)
{
    for (int i = 0; i < TEX_COUNT; i++) if (mat_valid[i]) { UnloadModel(mat_models[i]); mat_valid[i] = 0; }
    if (voxel_map_load(m->code)) {
        built_map_idx = m->index; built_w = m->w; built_h = m->h; built_tex_gen = textures_generation();
        return;
    }
    MeshBuf bufs[TEX_COUNT]; memset(bufs, 0, sizeof bufs);

    for (int gz = 0; gz < m->h; gz++) {
        for (int gx = 0; gx < m->w; gx++) {
            MapCell c = m->cells[gz][gx];
            if (c.low_dm == 0) {
                float x0 = (float)gx * MAP_CELL_SIZE, x1 = x0 + MAP_CELL_SIZE;
                float z0 = (float)gz * MAP_CELL_SIZE, z1 = z0 + MAP_CELL_SIZE;
                TexId ftex = c.floor_mat ? TEX_CONCRETE : TEX_FLOOR;
                mb_quad(&bufs[ftex], (Vector3){x0,0,z0},(Vector3){x0,0,z1},(Vector3){x1,0,z1},(Vector3){x1,0,z0},
                        (Vector3){0,1,0}, 1, 1,
                        floor_ao(m, gx, gz), floor_ao(m, gx, gz+1),
                        floor_ao(m, gx+1, gz+1), floor_ao(m, gx+1, gz));
            }
            TexId tid = (TexId)(c.mat + 1);
            if (tid < TEX_WALL || tid >= TEX_COUNT) tid = TEX_WALL;
            if (c.low_dm > 0) {
                emit_slab(&bufs[tid], m, gx, gz, 0.0f, (float)c.low_dm * 0.1f);
                // Sandstone edge parapet crown (replaces ugly flat dark-brown slab roof!)
                if (c.low_dm >= 52 && (c.mat == MAT_WALL || c.mat == MAT_TRIM)) {
                    int edge = (!neighbor_covers(m, gx+1, gz, 5.0f, 5.4f) || !neighbor_covers(m, gx-1, gz, 5.0f, 5.4f) ||
                                !neighbor_covers(m, gx, gz+1, 5.0f, 5.4f) || !neighbor_covers(m, gx, gz-1, 5.0f, 5.4f));
                    if (edge) emit_slab(&bufs[TEX_STEP], m, gx, gz, (float)c.low_dm * 0.1f, (float)c.low_dm * 0.1f + 0.55f);
                }
            }
            if (c.ceil_top_dm > c.ceil_bot_dm)
                emit_slab(&bufs[tid], m, gx, gz, (float)c.ceil_bot_dm * 0.1f, (float)c.ceil_top_dm * 0.1f);
        }
    }

    Shader wsh = shader_world_get();
    for (int i = 0; i < TEX_COUNT; i++) {
        if (!bufs[i].vcount) continue;
        Mesh mesh = { 0 };
        mesh.vertexCount = bufs[i].vcount; mesh.triangleCount = bufs[i].vcount / 3;
        mesh.vertices = bufs[i].pos; mesh.normals = bufs[i].nrm;
        mesh.texcoords = bufs[i].uv; mesh.colors = bufs[i].col;
        UploadMesh(&mesh, false);
        mat_models[i] = LoadModelFromMesh(mesh);
        mat_models[i].materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = textures_get(m->theme, (TexId)i);
        if (wsh.id > 0) mat_models[i].materials[0].shader = wsh;
        mat_valid[i] = 1;
    }
    built_map_idx = m->index; built_w = m->w; built_h = m->h; built_tex_gen = textures_generation();
}

void map_mesh_draw(const Map *m, int quality, float time_sec)
{
    if (built_map_idx != m->index || built_w != m->w || built_h != m->h || built_tex_gen != textures_generation())
        map_mesh_build(m);
    if (voxel_map_is_loaded()) {
        voxel_map_draw(quality);
        map_props_draw(m, quality, time_sec);
        return;
    }
    for (int i = 0; i < TEX_COUNT; i++) if (mat_valid[i]) DrawModel(mat_models[i], (Vector3){ 0, 0, 0 }, 1.0f, WHITE);
    map_skyline_draw(m, quality);
    map_props_draw(m, quality, time_sec);
}
