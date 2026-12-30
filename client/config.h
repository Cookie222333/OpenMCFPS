// Persistent OpenMCFPS configuration (INI) + full customizable crosshair & optic settings.
#ifndef CONFIG_H
#define CONFIG_H

#include "protocol.h"

typedef struct {
    int style;    // 0=static, 1=dynamic(move+recoil), 2=dot-only, 3=cross+dot
    int len;      // 0..20
    int thick;    // 1..6
    int gap;      // -4..16
    int outline;  // 0..3
    int tshape;   // 0/1 hide top line
    int dot;      // 0/1 center dot
    int r, g, b, a;
} CrosshairCfg;

typedef struct {
    char         name[NAME_LEN]; // MC username for Mojang skin & cape
    char         last_host[64];
    int          port;
    int          host_map;
    int          host_bots;
    int          host_mode;      // MODE_DEFUSE, MODE_FFA, MODE_TDM
    int          primary_weap;
    int          secondary_weap;
    int          lang;           // 0=ZH, 1=EN
    float        sensitivity;
    float        ads_sens_mult;  // ADS sensitivity multiplier (0.25..1.0)
    float        fov;
    float        volume;
    int          quality;        // 0=low, 1=med, 2=high, 3=ultra, 4=supreme
    float        shadow_strength;// 0.0..1.5 shadow contrast/intensity (default 1.0)
    float        shadow_size;    // 0.5..2.0 shadow range & softness scale (default 1.0)
    float        strafe_tilt_deg;// 0.0..5.0 deg (default 1.0 deg)
    int          menu_weapon;    // 0..35 custom showcase weapon/knife/C4 on main menu!
    int          fullscreen;     // 0=windowed, 1=native borderless fullscreen
    int          optic_color;    // 0=red, 1=emerald, 2=cyan, 3=gold
    int          sky_style;      // 0=map default, 1=desert noon, 2=sunset dusk, 3=ice aurora, 4=night sky
    int          show_fps;       // independent HUD FPS display toggle
    int          show_ping;      // independent HUD Ping display toggle
    int          show_tick;      // independent HUD server Tick display toggle
    int          avatar_style;   // 0=default, 1=emerald, 2=gold, 3=crimson frame
    char         avatar_path[160]; // optional custom PNG/JPG/BMP avatar image path
    int          sim_lag_ms;
    int          sim_loss_pct;
    uint8_t      pending_buy_item; // transient shop click item id
    CrosshairCfg xh;
} ClientConfig;

void config_defaults(ClientConfig *c);
void config_load(ClientConfig *c, const char *path);
void config_save(const ClientConfig *c, const char *path);
void xh_preset(CrosshairCfg *xh, int idx);

#endif
