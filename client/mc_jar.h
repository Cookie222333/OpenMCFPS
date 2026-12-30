// Dynamic MC Block Registry & 64x32 (2048-tile, 1024x512) GPU Atlas loader (runtime local MC .jar support).
#ifndef MC_JAR_H
#define MC_JAR_H

#include <stdint.h>
#include "raylib.h"

#define MC_ATL_COLS      64
#define MC_ATL_ROWS      32
#define MC_TILE_PX       16
#define MC_MAX_BLOCKS    2048
#define MC_CORE_WATER_ID 32

enum {
    MC_CAT_ALL     = 0,
    MC_CAT_CORE    = 1,
    MC_CAT_STONE   = 2,
    MC_CAT_WOOD    = 3,
    MC_CAT_NATURE  = 4,
    MC_CAT_METAL   = 5,
    MC_CAT_COLOR   = 6,
    MC_CAT_NETHER  = 7,
    MC_CAT_COUNT   = 8
};

typedef struct {
    char    name[48];
    uint8_t cat;
    uint8_t is_cutout;
    uint8_t is_glow;
    uint8_t is_water;
    uint8_t from_jar;
    Color   avg_col;
} McBlockInfo;

void               mc_jar_init(void);
void               mc_jar_shutdown(void);
int                mc_jar_load_file(const char *jar_path);
int                mc_jar_auto_load(void);
const char        *mc_jar_loaded_path(void);
int                mc_jar_block_count(void);      // total registered IDs: 1..count-1
int                mc_jar_loaded_from_jar(void);  // number of textures loaded from MC .jar
const McBlockInfo *mc_jar_info(int id);
int                mc_jar_find_or_add(const char *name);
Texture2D          mc_jar_atlas(void);
Rectangle          mc_jar_tile_src(int id);
const char        *mc_jar_cat_name(int cat);
uint8_t            mc_jar_classify(const char *name);

// Internal helpers shared with mc_jar_zip.c
int  mc_jar_register_rgba(const char *name, const unsigned char *rgba16x16, int from_jar);
void mc_jar_upload_atlas(void);
void mc_jar_save_path_cfg(const char *jar_path);

#endif
