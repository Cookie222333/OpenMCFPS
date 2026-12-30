// Internal server state shared across server/*.c modules (OpenMCFPS v8: 4-slot utility, DM prot/heal).
#ifndef SRV_STATE_H
#define SRV_STATE_H

#include "netutil.h"
#include "map.h"
#include "sim.h"
#include "lag_comp.h"

#define INPUT_QUEUE_LEN 8

typedef struct {
    int       active;
    uint8_t   type;           // NADE_HE / NADE_FLASH / NADE_SMOKE
    uint8_t   state;          // NSTATE_FLY / NSTATE_SMOKE
    int       owner_id;
    float     x, y, z, vx, vy, vz;
    float     timer;
} SrvNade;

typedef struct {
    int       used;
    int       is_bot;
    ENetPeer *peer;
    char      name[NAME_LEN];
    uint8_t   team;
    uint8_t   next_primary;   // 255 = no primary owned yet (pistol round!)
    uint8_t   next_secondary;
    uint16_t  money;          // CS2 $0..$16000
    uint8_t   armor;          // 0..100 Kevlar
    uint8_t   helmet;         // 0/1 Helmet
    uint8_t   nades[4];       // [0]=HE, [1]=Flash, [2]=Smoke, [3]=Molotov
    float     flash_t;        // remaining flashbang blind seconds
    float     spawn_prot_t;   // FFA/TDM 8s spawn protection timer
    PlayerSim sim;
    uint32_t  last_seq;
    InputCmd  last_cmd;
    InputCmd  queue[INPUT_QUEUE_LEN];
    int       q_head, q_count;
    uint8_t   kills, deaths;
    float     respawn_cd, hurt_timer, action_t, drop_cd;
    int       action_site;
    uint8_t   hit_seq, hit_is_head;
    float     hit_yaw;
    uint16_t  last_sw_seq;
    uint32_t  last_rx_ms;
} SrvPlayer;

typedef struct { float respawn_cd; } SrvPickup;

typedef struct {
    ENetHost  *host;
    int        owns_enet;
    Map        map;
    SrvPlayer  players[MAX_PLAYERS];
    SrvPickup  pickups[MAX_PICKUPS];
    SrvNade    nades[MAX_NADES];
    LagHistory lag;
    uint32_t   tick;
    int        map_index, game_mode, limit, time_limit, bot_count;
    int        match_state, round_phase;
    uint8_t    round_num, halftime_done, winner_id, score_t, score_ct;
    uint8_t    loss_streak[2]; // CS2 team loss bonus counter (0..4)
    int        bomb_planted_this_round;
    float      match_timer, buy_timer;
    uint8_t    bomb_state, bomb_site, action_prog;
    int8_t     bomb_carrier;
    float      bomb_x, bomb_y, bomb_z, bomb_timer;
    uint32_t   tx_bytes_sec, tx_last_ms;
    float      tx_kbps;
} SrvState;

void srv_broadcast(SrvState *s, const void *data, size_t len, int reliable);
void srv_send_to(SrvState *s, ENetPeer *peer, const void *data, size_t len, int reliable);
void combat_switch_weapon(SrvState *s, int id, uint8_t target_weap);
void combat_apply_damage(SrvState *s, int attacker, int victim, int dmg, int weapon, int hit_zone);

#endif
