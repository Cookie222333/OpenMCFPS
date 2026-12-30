// Public API for the authoritative game server (standalone exe & client Host thread).
#ifndef GAME_SERVER_H
#define GAME_SERVER_H

typedef struct {
    int         port;
    const char *bind_addr;   // NULL for ENET_HOST_ANY
    int         map_index;
    int         bot_count;
    int         limit;       // round_limit (defuse) or frag_limit (FFA/TDM)
    int         time_limit;
    int         game_mode;   // MODE_DEFUSE, MODE_FFA, MODE_TDM
    int         init_enet;
    const char *plugin_dir;  // optional folder of .dll/.so/.dylib server plugins (NULL to disable)
} SrvConfig;

int   srv_init(const SrvConfig *cfg);
void  srv_poll(int wait_ms);
void  srv_tick(void);
void  srv_shutdown(void);
float srv_tx_kbps(void);
int   srv_player_count(void);

#endif
