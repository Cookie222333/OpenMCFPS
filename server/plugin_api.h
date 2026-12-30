// OpenMCFPS Server Plugin SDK (C ABI v1) - zero external dependencies.
// Build a shared library (.dll on Windows, .so on Linux, .dylib on macOS) exporting
// `omcfps_plugin_entry`, then drop it into the server's `plugins/` folder.
#ifndef OMCFPS_PLUGIN_API_H
#define OMCFPS_PLUGIN_API_H

#include <stdint.h>

#define OMCFPS_PLUGIN_API_VERSION 1u

#ifdef _WIN32
#define OMCFPS_EXPORT __declspec(dllexport)
#else
#define OMCFPS_EXPORT __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    OMC_BOMB_PLANTED  = 1,
    OMC_BOMB_DEFUSED  = 2,
    OMC_BOMB_EXPLODED = 3
} OmcBombEvent;

typedef struct {
    int      id;
    int      is_bot;
    int      team;       // 0 = T, 1 = CT
    int      alive;
    int      hp;
    int      armor;
    int      helmet;
    int      money;
    int      weapon;     // WeaponId (0..WEAP_COUNT-1)
    int      kills;
    int      deaths;
    float    x, y, z;
    char     name[20];
} OmcPlayerView;

typedef struct {
    uint32_t api_version;
    void     (*log_msg)(const char *plugin_name, const char *msg);
    uint32_t (*get_tick)(void);
    int      (*get_game_mode)(void);               // 0=Defuse, 1=FFA, 2=TDM
    int      (*get_round_num)(void);
    void     (*get_scores)(int *score_t, int *score_ct);
    int      (*get_player_count)(void);
    int      (*get_player_info)(int id, OmcPlayerView *out); // returns 1 if valid
    void     (*give_money)(int id, int delta);               // clamped to 0..16000
    void     (*set_hp)(int id, int hp);                      // clamped to 1..100
    void     (*give_weapon)(int id, int weapon_id);          // equips weapon & refills ammo
} OmcHostApi;

typedef struct {
    uint32_t    api_version;                       // MUST be OMCFPS_PLUGIN_API_VERSION
    const char *name;
    const char *version;
    const char *author;
    int  (*on_init)(const OmcHostApi *host);       // return 0 on success
    void (*on_shutdown)(void);
    void (*on_tick)(uint32_t tick);
    void (*on_player_join)(int id, const char *name, int team, int is_bot);
    void (*on_player_leave)(int id, const char *name);
    void (*on_player_kill)(int attacker_id, int victim_id, int weapon_id, int headshot);
    void (*on_round_start)(int round_num);
    void (*on_round_end)(int round_num, int winner_team, int score_t, int score_ct);
    void (*on_bomb_event)(int event_type, int player_id, int site);
} OmcPluginInfo;

typedef const OmcPluginInfo *(*OmcPluginEntryFn)(void);

// Every plugin shared library MUST export this symbol:
//   OMCFPS_EXPORT const OmcPluginInfo *omcfps_plugin_entry(void);

#ifdef __cplusplus
}
#endif

#endif
