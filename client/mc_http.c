#include "mc_http.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <process.h>
#include <windows.h>
#include <winhttp.h>

#ifndef WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY
#define WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY 4
#endif

typedef struct { McThreadFn fn; void *ctx; } ThrArg;
static unsigned __stdcall win_tramp(void *p) {
    ThrArg a = *(ThrArg *)p; free(p); a.fn(a.ctx); return 0;
}
int mc_spawn_detached(McThreadFn fn, void *ctx) {
    ThrArg *a = (ThrArg *)malloc(sizeof(ThrArg));
    if (!a) return 0;
    a->fn = fn; a->ctx = ctx;
    HANDLE h = (HANDLE)_beginthreadex(NULL, 0, win_tramp, a, 0, NULL);
    if (!h) { free(a); return 0; }
    CloseHandle(h);
    return 1;
}
void mc_mkdir_cache(void) { _mkdir("cache"); _mkdir("cache/skins"); }

static int parse_url(const char *url, wchar_t *host, size_t host_cap,
                     wchar_t *path, size_t path_cap, int *is_https, INTERNET_PORT *port)
{
    *is_https = 0; *port = 80;
    const char *p = url;
    if (!strncmp(p, "https://", 8)) { *is_https = 1; *port = 443; p += 8; }
    else if (!strncmp(p, "http://", 7)) { p += 7; }
    else return 0;

    const char *slash = strchr(p, '/');
    size_t hlen = slash ? (size_t)(slash - p) : strlen(p);
    if (hlen == 0 || hlen >= host_cap) return 0;
    for (size_t i = 0; i < hlen; i++) host[i] = (wchar_t)(unsigned char)p[i];
    host[hlen] = 0;

    const char *pt = slash ? slash : "/";
    size_t plen = strlen(pt);
    if (plen >= path_cap) return 0;
    for (size_t i = 0; i < plen; i++) path[i] = (wchar_t)(unsigned char)pt[i];
    path[plen] = 0;
    return 1;
}

int mc_http_get(const char *url, uint8_t **out_buf, size_t *out_len)
{
    *out_buf = NULL; *out_len = 0;
    wchar_t host[256], path[512];
    int is_https = 0;
    INTERNET_PORT port = 443;
    if (!parse_url(url, host, 256, path, 512, &is_https, &port)) return 0;

    // Use AUTOMATIC_PROXY so Windows system proxies / VPNs / accelerators work seamlessly!
    HINTERNET ses = WinHttpOpen(L"OpenMCFPS/3.5", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!ses) {
        ses = WinHttpOpen(L"OpenMCFPS/3.5", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                          WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    }
    if (!ses) return 0;
    WinHttpSetTimeouts(ses, 8000, 8000, 8000, 12000);
    DWORD redir = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(ses, WINHTTP_OPTION_REDIRECT_POLICY, &redir, sizeof redir);

    HINTERNET con = WinHttpConnect(ses, host, port, 0);
    HINTERNET req = con ? WinHttpOpenRequest(con, L"GET", path, NULL, WINHTTP_NO_REFERER,
                                             WINHTTP_DEFAULT_ACCEPT_TYPES,
                                             is_https ? WINHTTP_FLAG_SECURE : 0) : NULL;
    int ok = 0;
    if (req && WinHttpSendRequest(req, WINHTTP_NO_ADDITIONAL_HEADERS, 0, NULL, 0, 0, 0) &&
        WinHttpReceiveResponse(req, NULL)) {
        DWORD status = 0, st_sz = sizeof status;
        WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            WINHTTP_HEADER_NAME_BY_INDEX, &status, &st_sz, WINHTTP_NO_HEADER_INDEX);
        if (status == 200) {
            uint8_t *buf = NULL;
            size_t total = 0, cap = 0;
            for (;;) {
                DWORD avail = 0;
                if (!WinHttpQueryDataAvailable(req, &avail) || avail == 0) break;
                if (total + avail > 1024 * 1024) break;
                if (total + avail + 1 > cap) {
                    size_t nc = cap ? cap * 2 : 8192;
                    while (nc < total + avail + 1) nc *= 2;
                    uint8_t *nb = (uint8_t *)realloc(buf, nc);
                    if (!nb) { free(buf); buf = NULL; break; }
                    buf = nb; cap = nc;
                }
                DWORD got = 0;
                if (!WinHttpReadData(req, buf + total, avail, &got) || got == 0) break;
                total += got;
            }
            if (buf && total > 0) {
                buf[total] = 0;
                *out_buf = buf; *out_len = total; ok = 1;
            } else free(buf);
        }
    }
    if (req) WinHttpCloseHandle(req);
    if (con) WinHttpCloseHandle(con);
    WinHttpCloseHandle(ses);
    return ok;
}
#else
#include <pthread.h>
#include <sys/stat.h>

typedef struct { McThreadFn fn; void *ctx; } ThrArg;
static void *posix_tramp(void *p) {
    ThrArg a = *(ThrArg *)p; free(p); a.fn(a.ctx); return NULL;
}
int mc_spawn_detached(McThreadFn fn, void *ctx) {
    ThrArg *a = (ThrArg *)malloc(sizeof(ThrArg));
    if (!a) return 0;
    a->fn = fn; a->ctx = ctx;
    pthread_t th;
    if (pthread_create(&th, NULL, posix_tramp, a) != 0) { free(a); return 0; }
    pthread_detach(th);
    return 1;
}
void mc_mkdir_cache(void) { mkdir("cache", 0755); mkdir("cache/skins", 0755); }
int mc_http_get(const char *url, uint8_t **out_buf, size_t *out_len)
{
    *out_buf = NULL; *out_len = 0;
    for (const char *p = url; *p; p++) {
        char c = *p;
        if (!( (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
               c == ':' || c == '/' || c == '.' || c == '-' || c == '_' || c == '%' || c == '?' || c == '=' ))
            return 0;
    }
    char cmd[768];
    snprintf(cmd, sizeof cmd, "curl -fsSL --max-time 10 '%s'", url);
    FILE *fp = popen(cmd, "r");
    if (!fp) return 0;
    uint8_t *buf = NULL;
    size_t total = 0, cap = 0;
    uint8_t tmp[4096];
    for (;;) {
        size_t n = fread(tmp, 1, sizeof tmp, fp);
        if (n == 0) break;
        if (total + n > 1024 * 1024) break;
        if (total + n + 1 > cap) {
            size_t nc = cap ? cap * 2 : 8192;
            while (nc < total + n + 1) nc *= 2;
            uint8_t *nb = (uint8_t *)realloc(buf, nc);
            if (!nb) { free(buf); pclose(fp); return 0; }
            buf = nb; cap = nc;
        }
        memcpy(buf + total, tmp, n);
        total += n;
    }
    int rc = pclose(fp);
    if (rc == 0 && buf && total > 0) {
        buf[total] = 0; *out_buf = buf; *out_len = total; return 1;
    }
    free(buf);
    return 0;
}
#endif

int mc_json_str(const char *json, const char *key, char *out, size_t cap)
{
    char pat[48];
    snprintf(pat, sizeof pat, "\"%s\"", key);
    const char *p = strstr(json, pat);
    if (!p) return 0;
    p = strchr(p + strlen(pat), ':');
    if (!p) return 0;
    while (*p == ':' || *p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (*p != '"') return 0;
    p++;
    size_t i = 0;
    while (*p && *p != '"' && i + 1 < cap) out[i++] = *p++;
    out[i] = 0;
    return i > 0;
}

static int b64_val(char c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    return c == '+' ? 62 : (c == '/' ? 63 : -1);
}

char *mc_b64_decode(const char *in)
{
    size_t len = strlen(in), oi = 0;
    char *out = (char *)calloc(1, len + 4);
    if (!out) return NULL;
    int val = 0, valb = -8;
    for (size_t i = 0; i < len && in[i] != '='; i++) {
        int d = b64_val(in[i]);
        if (d < 0) continue;
        val = (val << 6) + d; valb += 6;
        if (valb >= 0) { out[oi++] = (char)((val >> valb) & 0xFF); valb -= 8; }
    }
    return out;
}
