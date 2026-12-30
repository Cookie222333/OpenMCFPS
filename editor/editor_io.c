#include "editor_io.h"
#include "mc_jar.h"
#include "voxel_col.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FILE *open_map_read(const char *code, const char *ext)
{
    const char *pf[3] = { "assets/maps/", "../assets/maps/", "../../assets/maps/" };
    char path[192];
    for (int i = 0; i < 3; i++) {
        snprintf(path, sizeof path, "%s%s.%s", pf[i], code, ext);
        FILE *fp = fopen(path, ext[0] == 'o' ? "rb" : "r");
        if (fp) return fp;
    }
    return NULL;
}

uint16_t ed_get(const EditorMap *em, int x, int y, int z)
{ return (!em || !em->data || x < 0 || y < 0 || z < 0 || x >= em->sx || y >= em->sy || z >= em->sz) ? 0 : em->data[((size_t)y * (size_t)em->sz + (size_t)z) * (size_t)em->sx + (size_t)x]; }
void ed_set(EditorMap *em, int x, int y, int z, uint16_t val)
{ if (em && em->data && x >= 0 && y >= 0 && z >= 0 && x < em->sx && y < em->sy && z < em->sz) { em->data[((size_t)y * (size_t)em->sz + (size_t)z) * (size_t)em->sx + (size_t)x] = val; em->dirty = 1; } }
void ed_map_free(EditorMap *em) { if (em) { free(em->data); memset(em, 0, sizeof *em); } }

void ed_map_create_flat(EditorMap *em, const char *code, int sx, int sy, int sz)
{
    ed_map_free(em);
    if (sx < 16) sx = 16; if (sy < 12) sy = 12; if (sz < 16) sz = 16;
    size_t total = (size_t)sx * (size_t)sy * (size_t)sz;
    em->data = (uint16_t *)calloc(total, sizeof(uint16_t));
    if (!em->data) return;
    em->sx = sx; em->sy = sy; em->sz = sz;
    em->scale = 1.0f;
    em->ox = -(float)sx * 0.5f; em->oy = -2.0f; em->oz = -(float)sz * 0.5f;
    em->theme = 0;
    snprintf(em->code, sizeof em->code, "%s", (code && code[0]) ? code : "custom_map");
    for (int z = 0; z < sz; z++) {
        for (int x = 0; x < sx; x++) {
            ed_set(em, x, 0, z, VCELL_MAKE(9, VSHAPE_FULL));
            ed_set(em, x, 1, z, VCELL_MAKE(1, VSHAPE_FULL));
            if (x == 0 || z == 0 || x == sx - 1 || z == sz - 1)
                for (int y = 2; y <= 5; y++) ed_set(em, x, y, z, VCELL_MAKE(10, VSHAPE_FULL));
        }
    }
    em->spawn_t[0][0] = -16.0f; em->spawn_t[0][1] = 0.05f; em->spawn_t[0][2] = 0.0f; em->spawn_t_n = 1;
    em->spawn_ct[0][0] = 16.0f; em->spawn_ct[0][1] = 0.05f; em->spawn_ct[0][2] = 0.0f; em->spawn_ct_n = 1;
    em->site_a[0] = 0.0f; em->site_a[1] = 0.05f; em->site_a[2] = -14.0f; em->has_site_a = 1;
    em->site_b[0] = 0.0f; em->site_b[1] = 0.05f; em->site_b[2] = 14.0f; em->has_site_b = 1;
    em->loaded = 1; em->dirty = 1;
}

static int load_from_fp(EditorMap *em, FILE *fp, FILE *tf, const char *code)
{
    char magic[4]; uint16_t sx, sy, sz; float ox, oy, oz, sc; uint32_t rle_n;
    if (fread(magic, 1, 4, fp) != 4 || (memcmp(magic, "OMCV", 4) != 0 && memcmp(magic, "OMC3", 4) != 0) ||
        fread(&sx, 2, 1, fp) != 1 || fread(&sy, 2, 1, fp) != 1 || fread(&sz, 2, 1, fp) != 1 ||
        fread(&ox, 4, 1, fp) != 1 || fread(&oy, 4, 1, fp) != 1 || fread(&oz, 4, 1, fp) != 1 ||
        fread(&sc, 4, 1, fp) != 1) return 0;
    int is_v3 = (magic[3] == '3');
    uint16_t remap[MC_MAX_BLOCKS];
    for (int i = 0; i < MC_MAX_BLOCKS; i++) remap[i] = (uint16_t)i;
    if (is_v3) {
        uint16_t pal_n = 0;
        if (fread(&pal_n, 2, 1, fp) != 1) return 0;
        for (uint16_t i = 0; i < pal_n; i++) {
            uint8_t len = 0; char bname[64];
            if (fread(&len, 1, 1, fp) != 1) return 0;
            if (len >= sizeof bname) len = sizeof bname - 1;
            if (len > 0 && fread(bname, 1, len, fp) != len) return 0;
            bname[len] = '\0';
            if (i + 1 < MC_MAX_BLOCKS) remap[i + 1] = (uint16_t)mc_jar_find_or_add(bname);
        }
    }
    if (fread(&rle_n, 4, 1, fp) != 1) return 0;
    size_t total = (size_t)sx * (size_t)sy * (size_t)sz;
    if (total == 0 || total > 192u * 64u * 192u) return 0;
    em->data = (uint16_t *)calloc(total, sizeof(uint16_t));
    if (!em->data) return 0;
    for (uint32_t i = 0, pos = 0; i < rle_n && pos < total; i++) {
        uint16_t run = 0, cell = 0; uint8_t bid = 0;
        if (fread(&run, 2, 1, fp) != 1) break;
        if (is_v3) { if (fread(&cell, 2, 1, fp) != 1) break; uint16_t m = VCELL_MAT(cell); if (m > 0 && m < MC_MAX_BLOCKS) cell = VCELL_MAKE(remap[m], VCELL_SHAPE(cell)); }
        else { if (fread(&bid, 1, 1, fp) != 1) break; cell = VCELL_FROM_V2(bid); }
        if (pos + run > total) run = (uint16_t)(total - pos);
        if (VCELL_MAT(cell) > 0) for (uint16_t k = 0; k < run; k++) em->data[pos + k] = cell;
        pos += run;
    }
    em->sx = sx; em->sy = sy; em->sz = sz; em->ox = ox; em->oy = oy; em->oz = oz; em->scale = sc > 0.1f ? sc : 1.0f;
    snprintf(em->code, sizeof em->code, "%s", code); em->loaded = 1;
    if (tf) {
        char line[256];
        while (fgets(line, sizeof line, tf)) {
            float x, y, z;
            if (strncmp(line, "@theme ", 7) == 0) {
                if (strncmp(line+7,"sand",4)==0) em->theme=0; else if (strncmp(line+7,"mirage",6)==0) em->theme=1;
                else if (strncmp(line+7,"ice",3)==0) em->theme=2; else if (strncmp(line+7,"arena",5)==0) em->theme=3; else em->theme=atoi(line+7);
            } else if (sscanf(line, "@site_a_w %f %f %f", &x, &y, &z) == 3) { em->site_a[0]=x; em->site_a[1]=y; em->site_a[2]=z; em->has_site_a=1; }
            else if (sscanf(line, "@site_b_w %f %f %f", &x, &y, &z) == 3) { em->site_b[0]=x; em->site_b[1]=y; em->site_b[2]=z; em->has_site_b=1; }
            else if (sscanf(line, "@spawn_t_w %f %f %f", &x, &y, &z) == 3 && em->spawn_t_n < ED_MAX_SPAWNS) { em->spawn_t[em->spawn_t_n][0]=x; em->spawn_t[em->spawn_t_n][1]=y; em->spawn_t[em->spawn_t_n][2]=z; em->spawn_t_n++; }
            else if (sscanf(line, "@spawn_ct_w %f %f %f", &x, &y, &z) == 3 && em->spawn_ct_n < ED_MAX_SPAWNS) { em->spawn_ct[em->spawn_ct_n][0]=x; em->spawn_ct[em->spawn_ct_n][1]=y; em->spawn_ct[em->spawn_ct_n][2]=z; em->spawn_ct_n++; }
        }
    }
    return 1;
}

int ed_map_load(EditorMap *em, const char *code)
{
    ed_map_free(em);
    if (!code || !code[0]) return 0;
    mc_jar_init();
    FILE *fp = open_map_read(code, "omcv"); if (!fp) return 0;
    FILE *tf = open_map_read(code, "txt");
    int ok = load_from_fp(em, fp, tf, code);
    fclose(fp); if (tf) fclose(tf);
    return ok;
}

int ed_map_load_path(EditorMap *em, const char *omcv_path)
{
    ed_map_free(em);
    if (!omcv_path || !omcv_path[0]) return 0;
    mc_jar_init();
    FILE *fp = fopen(omcv_path, "rb"); if (!fp) return 0;
    const char *s1 = strrchr(omcv_path, '/'), *s2 = strrchr(omcv_path, '\\');
    const char *base = (s1 > s2 ? s1 : s2); base = base ? base + 1 : omcv_path;
    char code[32] = { 0 };
    for (int i = 0; base[i] && base[i] != '.' && i < 30; i++) code[i] = base[i];
    if (!code[0]) snprintf(code, sizeof code, "custom_map");
    char tpath[320]; snprintf(tpath, sizeof tpath, "%s", omcv_path);
    char *dot = strrchr(tpath, '.');
    if (dot) snprintf(dot, sizeof tpath - (size_t)(dot - tpath), ".txt");
    FILE *tf = fopen(tpath, "r");
    int ok = load_from_fp(em, fp, tf, code);
    fclose(fp); if (tf) fclose(tf);
    return ok;
}

static int write_omc3_file(const EditorMap *em, const char *path)
{
    FILE *fp = fopen(path, "wb");
    if (!fp) return 0;
    size_t total = (size_t)em->sx * (size_t)em->sy * (size_t)em->sz;

    // Build compact palette of only block IDs used in this map
    uint16_t id_to_pal[MC_MAX_BLOCKS] = { 0 };
    uint16_t pal_to_id[MC_MAX_BLOCKS] = { 0 };
    uint16_t pal_n = 0;
    for (size_t i = 0; i < total; i++) {
        uint16_t m = VCELL_MAT(em->data[i]);
        if (m > 0 && m < MC_MAX_BLOCKS && id_to_pal[m] == 0) {
            pal_n++;
            id_to_pal[m] = pal_n;
            pal_to_id[pal_n] = m;
        }
    }

    uint32_t rle_n = 0;
    for (size_t i = 0; i < total; ) {
        uint16_t v = em->data[i];
        size_t j = i + 1;
        while (j < total && em->data[j] == v && (j - i) < 65535u) j++;
        rle_n++;
        i = j;
    }

    uint16_t sx = (uint16_t)em->sx, sy = (uint16_t)em->sy, sz = (uint16_t)em->sz;
    fwrite("OMC3", 1, 4, fp);
    fwrite(&sx, 2, 1, fp); fwrite(&sy, 2, 1, fp); fwrite(&sz, 2, 1, fp);
    fwrite(&em->ox, 4, 1, fp); fwrite(&em->oy, 4, 1, fp); fwrite(&em->oz, 4, 1, fp);
    fwrite(&em->scale, 4, 1, fp);
    fwrite(&pal_n, 2, 1, fp);
    for (uint16_t p = 1; p <= pal_n; p++) {
        const McBlockInfo *bi = mc_jar_info(pal_to_id[p]);
        const char *nm = (bi && bi->name[0]) ? bi->name : "core_sandstone";
        uint8_t len = (uint8_t)strlen(nm);
        fwrite(&len, 1, 1, fp);
        fwrite(nm, 1, len, fp);
    }
    fwrite(&rle_n, 4, 1, fp);
    for (size_t i = 0; i < total; ) {
        uint16_t v = em->data[i];
        size_t j = i + 1;
        while (j < total && em->data[j] == v && (j - i) < 65535u) j++;
        uint16_t run = (uint16_t)(j - i);
        uint16_t m = VCELL_MAT(v);
        uint16_t out_c = (m > 0 && m < MC_MAX_BLOCKS) ? VCELL_MAKE(id_to_pal[m], VCELL_SHAPE(v)) : 0;
        fwrite(&run, 2, 1, fp);
        fwrite(&out_c, 2, 1, fp);
        i = j;
    }
    fclose(fp);
    return 1;
}

static int write_txt_file(const EditorMap *em, const char *path)
{
    static const char *THEMES[4] = { "sand", "mirage", "ice", "arena" };
    FILE *fp = fopen(path, "w");
    if (!fp) return 0;
    float cs = (em->sx * em->scale) / 60.0f;
    if (cs < 1.5f) cs = 2.0f;
    fprintf(fp, "@theme %s\n@cell_size %.2f\n", THEMES[(em->theme >= 0 && em->theme < 4) ? em->theme : 0], cs);
    if (em->has_site_a) fprintf(fp, "@site_a_w %.2f %.2f %.2f %.2f\n", em->site_a[0], em->site_a[1], em->site_a[2], 5.80f * (cs / 2.0f));
    if (em->has_site_b) fprintf(fp, "@site_b_w %.2f %.2f %.2f %.2f\n", em->site_b[0], em->site_b[1], em->site_b[2], 6.20f * (cs / 2.0f));
    for (int i = 0; i < em->spawn_t_n; i++)
        fprintf(fp, "@spawn_t_w %.2f %.2f %.2f\n", em->spawn_t[i][0], em->spawn_t[i][1], em->spawn_t[i][2]);
    for (int i = 0; i < em->spawn_ct_n; i++)
        fprintf(fp, "@spawn_ct_w %.2f %.2f %.2f\n", em->spawn_ct[i][0], em->spawn_ct[i][1], em->spawn_ct[i][2]);

    for (int gz = 0; gz < 60; gz++) {
        char row[61];
        for (int gx = 0; gx < 60; gx++) {
            float wx = (gx + 0.5f) * cs, wz = (gz + 0.5f) * cs;
            int vx = (int)floorf((wx - em->ox) / em->scale), vz = (int)floorf((wz - em->oz) / em->scale);
            char ch = '#';
            if (vx >= 0 && vx < em->sx && vz >= 0 && vz < em->sz) {
                for (int vy = em->sy - 3; vy >= 1; vy--) {
                    if (VCELL_MAT(ed_get(em, vx, vy, vz)) > 0 &&
                        VCELL_MAT(ed_get(em, vx, vy + 1, vz)) == 0 &&
                        VCELL_MAT(ed_get(em, vx, vy + 2, vz)) == 0) { ch = '.'; break; }
                }
            }
            row[gx] = ch;
        }
        row[60] = '\0';
        fprintf(fp, "%s\n", row);
    }
    fclose(fp);
    return 1;
}

int ed_write_pair(const EditorMap *em, const char *omcv_path, const char *txt_path)
{
    return write_omc3_file(em, omcv_path) && write_txt_file(em, txt_path);
}

int ed_map_save(EditorMap *em)
{
    if (!em || !em->loaded) return 0;
    const char *dirs[3] = { "assets/maps/", "build/bin/assets/maps/", "../../assets/maps/" };
    int saved = 0;
    for (int i = 0; i < 3; i++) {
        char p1[192], p2[192];
        snprintf(p1, sizeof p1, "%s%s.omcv", dirs[i], em->code);
        snprintf(p2, sizeof p2, "%s%s.txt", dirs[i], em->code);
        if (ed_write_pair(em, p1, p2)) saved = 1;
    }
    if (saved) em->dirty = 0;
    return saved;
}

EdRayHit ed_raycast(const EditorMap *em, float ox, float oy, float oz,
                    float dx, float dy, float dz, float max_dist)
{
    EdRayHit out; memset(&out, 0, sizeof out);
    if (!em || !em->loaded) return out;
    float s = em->scale;
    float rx = (ox - em->ox) / s, ry = (oy - em->oy) / s, rz = (oz - em->oz) / s;
    float ddx = dx / s, ddy = dy / s, ddz = dz / s;
    int vx = (int)floorf(rx), vy = (int)floorf(ry), vz = (int)floorf(rz);
    int sx = (ddx >= 0) ? 1 : -1, sy = (ddy >= 0) ? 1 : -1, sz = (ddz >= 0) ? 1 : -1;
    float tx_d = (fabsf(ddx) > 1e-6f) ? fabsf(1.0f / ddx) : 1e30f;
    float ty_d = (fabsf(ddy) > 1e-6f) ? fabsf(1.0f / ddy) : 1e30f;
    float tz_d = (fabsf(ddz) > 1e-6f) ? fabsf(1.0f / ddz) : 1e30f;
    float tx_m = (fabsf(ddx) > 1e-6f) ? ((sx > 0 ? (vx + 1 - rx) : (rx - vx)) * tx_d) : 1e30f;
    float ty_m = (fabsf(ddy) > 1e-6f) ? ((sy > 0 ? (vy + 1 - ry) : (ry - vy)) * ty_d) : 1e30f;
    float tz_m = (fabsf(ddz) > 1e-6f) ? ((sz > 0 ? (vz + 1 - rz) : (rz - vz)) * tz_d) : 1e30f;
    float t = 0.0f; int lnx = 0, lny = 0, lnz = 0;
    for (int it = 0; it < 256 && t <= max_dist; it++) {
        if (vx >= 0 && vx < em->sx && vy >= 0 && vy < em->sy && vz >= 0 && vz < em->sz) {
            if (VCELL_MAT(ed_get(em, vx, vy, vz)) > 0) {
                out.hit = 1; out.vx = vx; out.vy = vy; out.vz = vz;
                out.nx = lnx; out.ny = lny; out.nz = lnz; out.dist = t;
                return out;
            }
        }
        if (tx_m < ty_m) {
            if (tx_m < tz_m) { t = tx_m; tx_m += tx_d; vx += sx; lnx = -sx; lny = 0; lnz = 0; }
            else { t = tz_m; tz_m += tz_d; vz += sz; lnx = 0; lny = 0; lnz = -sz; }
        } else {
            if (ty_m < tz_m) { t = ty_m; ty_m += ty_d; vy += sy; lnx = 0; lny = -sy; lnz = 0; }
            else { t = tz_m; tz_m += tz_d; vz += sz; lnx = 0; lny = 0; lnz = -sz; }
        }
    }
    return out;
}
