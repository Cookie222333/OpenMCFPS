// Client-side ENet networking (protocol v5: reliable weapon switch, buy cooldown, aim punch).
#ifndef NET_CLIENT_H
#define NET_CLIENT_H

#include "protocol.h"

typedef enum { NET_OFFLINE, NET_CONNECTING, NET_CONNECTED, NET_FAILED } NetState;

typedef struct {
    int     active;
    int     is_bot;
    uint8_t team;
    char    name[NAME_LEN];
} NetRosterEntry;

typedef struct { float tx_kbps, rx_kbps; int ping_ms, sim_lag_ms, sim_loss_pct; } NetStats;

int                   net_init(void);
void                  net_connect(const char *host, int port, const char *name);
void                  net_disconnect(void);
void                  net_poll(void);
void                  net_shutdown(void);
void                  net_send_input(const MsgInput *in);
void                  net_send_loadout(uint8_t primary, uint8_t secondary);
void                  net_send_switch_weap(uint8_t weapon, uint16_t switch_seq);
void                  net_send_buy_item(uint8_t item);
void                  net_send_throw_nade(uint8_t nade_type, float yaw, float pitch);
void                  net_set_sim(int lag_ms, int loss_pct);
NetState              net_state(void);
int                   net_player_id(void);
const char           *net_state_text(void);
const NetStats       *net_stats(void);
const NetRosterEntry *net_roster(int id);

int net_take_welcome(MsgWelcome *out);
int net_pop_snapshot(MsgSnapshot *out);
int net_pop_shot(MsgShot *out);
int net_pop_kill(MsgKill *out);
int net_pop_match(MsgMatch *out);
int net_pop_round(MsgRound *out);

#endif
