// Cross-platform dynamic server plugin loader (.dll / .so / .dylib) — isolated from enet.h / raylib.h.
#include "plugin_host.h"

#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
typedef HMODULE PlgLib;
#define PLG_EXT ".dll"
#else
#include <dirent.h>
#include <dlfcn.h>
typedef void *PlgLib;
#ifdef __APPLE__
#define PLG_EXT ".dylib"
#else
#define PLG_EXT ".so"
#endif
#endif

#define MAX_PLUGINS 32

typedef struct {
    PlgLib               lib;
    const OmcPluginInfo *info;
} LoadedPlugin;

static LoadedPlugin g_plugins[MAX_PLUGINS];
static int          g_plugin_count = 0;

static int has_ext(const char *name, const char *ext)
{
    size_t nl = strlen(name), el = strlen(ext);
    if (nl <= el) return 0;
    const char *s = name + (nl - el);
    for (size_t i = 0; i < el; i++) {
        char a = s[i], b = ext[i];
        if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
        if (a != b) return 0;
    }
    return 1;
}

static void unload_lib(PlgLib lib)
{
    if (!lib) return;
#ifdef _WIN32
    FreeLibrary(lib);
#else
    dlclose(lib);
#endif
}

static void try_load_one(const char *path, const OmcHostApi *host_api)
{
    if (g_plugin_count >= MAX_PLUGINS) return;
#ifdef _WIN32
    PlgLib lib = LoadLibraryA(path);
    if (!lib) { fprintf(stderr, "[plugin] LoadLibrary failed: %s (err=%lu)\n", path, (unsigned long)GetLastError()); return; }
    OmcPluginEntryFn entry = (OmcPluginEntryFn)(void *)GetProcAddress(lib, "omcfps_plugin_entry");
#else
    PlgLib lib = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!lib) { fprintf(stderr, "[plugin] dlopen failed: %s (%s)\n", path, dlerror()); return; }
    OmcPluginEntryFn entry = NULL;
    *(void **)(&entry) = dlsym(lib, "omcfps_plugin_entry");
#endif
    if (!entry) {
        fprintf(stderr, "[plugin] missing omcfps_plugin_entry in %s\n", path);
        unload_lib(lib);
        return;
    }
    const OmcPluginInfo *info = entry();
    if (!info || info->api_version != OMCFPS_PLUGIN_API_VERSION || !info->name) {
        fprintf(stderr, "[plugin] incompatible API version in %s (expected v%u)\n",
                path, OMCFPS_PLUGIN_API_VERSION);
        unload_lib(lib);
        return;
    }
    if (info->on_init && info->on_init(host_api) != 0) {
        fprintf(stderr, "[plugin] '%s' on_init() returned error, skipped\n", info->name);
        unload_lib(lib);
        return;
    }
    g_plugins[g_plugin_count].lib  = lib;
    g_plugins[g_plugin_count].info = info;
    g_plugin_count++;
    printf("[plugin] loaded '%s' v%s by %s (%s)\n",
           info->name, info->version ? info->version : "?",
           info->author ? info->author : "unknown", path);
}

int plugin_host_init(const char *dir, const OmcHostApi *host_api)
{
    plugin_host_shutdown();
    if (!dir || !dir[0] || !host_api) return 0;

#ifdef _WIN32
    char pattern[512];
    snprintf(pattern, sizeof pattern, "%s\\*%s", dir, PLG_EXT);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        char full[512];
        snprintf(full, sizeof full, "%s\\%s", dir, fd.cFileName);
        try_load_one(full, host_api);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
#else
    DIR *dp = opendir(dir);
    if (!dp) return 0;
    struct dirent *de;
    while ((de = readdir(dp)) != NULL) {
        if (de->d_name[0] == '.') continue;
        if (!has_ext(de->d_name, PLG_EXT)) continue;
        char full[512];
        snprintf(full, sizeof full, "%s/%s", dir, de->d_name);
        try_load_one(full, host_api);
    }
    closedir(dp);
#endif
    if (g_plugin_count > 0)
        printf("[plugin] %d server plugin(s) active from '%s'\n", g_plugin_count, dir);
    return g_plugin_count;
}

void plugin_host_shutdown(void)
{
    for (int i = g_plugin_count - 1; i >= 0; i--) {
        if (g_plugins[i].info && g_plugins[i].info->on_shutdown)
            g_plugins[i].info->on_shutdown();
        unload_lib(g_plugins[i].lib);
    }
    memset(g_plugins, 0, sizeof g_plugins);
    g_plugin_count = 0;
}

int plugin_host_count(void) { return g_plugin_count; }

void plugin_fire_tick(uint32_t tick)
{
    for (int i = 0; i < g_plugin_count; i++)
        if (g_plugins[i].info->on_tick) g_plugins[i].info->on_tick(tick);
}

void plugin_fire_join(int id, const char *name, int team, int is_bot)
{
    for (int i = 0; i < g_plugin_count; i++)
        if (g_plugins[i].info->on_player_join)
            g_plugins[i].info->on_player_join(id, name ? name : "", team, is_bot);
}

void plugin_fire_leave(int id, const char *name)
{
    for (int i = 0; i < g_plugin_count; i++)
        if (g_plugins[i].info->on_player_leave)
            g_plugins[i].info->on_player_leave(id, name ? name : "");
}

void plugin_fire_kill(int attacker_id, int victim_id, int weapon_id, int headshot)
{
    for (int i = 0; i < g_plugin_count; i++)
        if (g_plugins[i].info->on_player_kill)
            g_plugins[i].info->on_player_kill(attacker_id, victim_id, weapon_id, headshot);
}

void plugin_fire_round_start(int round_num)
{
    for (int i = 0; i < g_plugin_count; i++)
        if (g_plugins[i].info->on_round_start) g_plugins[i].info->on_round_start(round_num);
}

void plugin_fire_round_end(int round_num, int winner_team, int score_t, int score_ct)
{
    for (int i = 0; i < g_plugin_count; i++)
        if (g_plugins[i].info->on_round_end)
            g_plugins[i].info->on_round_end(round_num, winner_team, score_t, score_ct);
}

void plugin_fire_bomb(int event_type, int player_id, int site)
{
    for (int i = 0; i < g_plugin_count; i++)
        if (g_plugins[i].info->on_bomb_event)
            g_plugins[i].info->on_bomb_event(event_type, player_id, site);
}
