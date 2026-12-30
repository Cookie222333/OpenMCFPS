// Async Mojang public API skin & cape fetcher + local disk cache.
#ifndef MC_SKIN_H
#define MC_SKIN_H

#include "raylib.h"

typedef struct {
    Texture2D skin;
    Texture2D cape;
    int       has_cape;
    int       has_hat;
    int       is_slim;
    int       loaded_official;
} McSkin;

void          mc_skin_init(void);
void          mc_skin_poll(void);          // call once per frame on main thread to upload textures
void          mc_skin_request(const char *username);
void          mc_skin_request_blocking(const char *username); // for --viewer CLI
const McSkin *mc_skin_get(const char *username);
const char   *mc_skin_status(const char *username);
void          mc_skin_shutdown(void);

#endif
