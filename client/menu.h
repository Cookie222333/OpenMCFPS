// OpenMCFPS v3 modular responsive menu system (separate modules per screen).
#ifndef MENU_H
#define MENU_H

#include "config.h"
#include "game_client.h"

typedef enum {
    SCR_MAIN = 0,
    SCR_JOIN,
    SCR_HOST,
    SCR_BUY,       // Armory (from main menu) or in-game Buy Menu [B]
    SCR_SKIN,
    SCR_SETTINGS,
    SCR_PLAYING,
    SCR_PAUSED
} UiScreen;

typedef enum {
    ACT_NONE = 0,
    ACT_JOIN,
    ACT_HOST,
    ACT_SOLO,
    ACT_RESUME,
    ACT_RECONNECT,
    ACT_DISCONNECT,
    ACT_SAVE_SETTINGS,
    ACT_APPLY_LOADOUT,
    ACT_TOGGLE_SPEC,
    ACT_QUIT
} MenuAction;

MenuAction menu_update_draw(UiScreen *scr, ClientConfig *cfg, const ClientWorld *w, const char *net_msg);

// Per-page screen renderers (each in its own clean <=300-line module)
MenuAction ui_draw_join(UiScreen *scr, ClientConfig *cfg, const char *net_msg);
MenuAction ui_draw_host(UiScreen *scr, ClientConfig *cfg);
MenuAction ui_draw_buy(UiScreen *scr, ClientConfig *cfg, const ClientWorld *w, UiScreen ret_scr);
MenuAction ui_draw_skin(UiScreen *scr, ClientConfig *cfg, float time_sec);
MenuAction ui_draw_settings(UiScreen *scr, ClientConfig *cfg, UiScreen ret_scr);

#endif
