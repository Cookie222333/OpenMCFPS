// Minimal OS-native HTTPS GET + Mojang API async skin fetcher (NO raylib.h include).
#ifndef MC_HTTP_H
#define MC_HTTP_H

#include <stddef.h>
#include <stdint.h>

typedef void (*McThreadFn)(void *ctx);

int   mc_http_get(const char *url, uint8_t **out_buf, size_t *out_len);
int   mc_spawn_detached(McThreadFn fn, void *ctx);
void  mc_mkdir_cache(void);
int   mc_json_str(const char *json, const char *key, char *out, size_t cap);
char *mc_b64_decode(const char *in);

#endif
