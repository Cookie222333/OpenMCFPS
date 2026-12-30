// OpenMCFPS wire protocol v8: 4-slot utility (HE/Flash/Smoke/Molotov), DM 8s spawn prot & heal, AWP power.
#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <math.h>
#include <stdint.h>

#define PROTOCOL_VERSION   8
#define DEFAULT_PORT       27015
#define MAX_PLAYERS        10
#define MAX_PICKUPS        16
#define MAX_NADES          12
#define TICK_RATE          30
#define TICK_DT            (1.0f / (float)TICK_RATE)
#define NAME_LEN           24
#define WEAP_COUNT         36       // 0=Knife, 1..10=Pistols, 11..17=SMG, 18..23=Heavy, 24..34=Rifles/Snipers, 35=C4
#define DEFAULT_ROUND_LIM  13
#define DEFAULT_FRAG_LIM   20
#define DEFAULT_TIME_LIM   240
#define RESPAWN_TIME       2.5f
#define FREEZE_TIME        5.0f
#define BUY_WINDOW_TIME    20.0f
#define ROUND_TIME         115.0f
#define ROUND_END_TIME     5.0f
#define BOMB_FUSE_TIME     40.0f
#define BOMB_PLANT_TIME    3.2f
#define BOMB_DEFUSE_TIME   5.0f
#define INTERMISSION_TIME  7.0f

// Authentic CS2 Economy constants
#define START_MONEY        800
#define MAX_MONEY          16000
#define PRICE_KEVLAR       650
#define PRICE_HELMET       1000
#define PRICE_HE           300
#define PRICE_FLASH        200
#define PRICE_SMOKE        300
#define PRICE_MOLOTOV      400
#define MAX_TOTAL_NADES    4
#define DM_SPAWN_PROT_SEC  8.0f

#define POS_SCALE          128.0f
#define ANG_SCALE          10000.0f
#define TINY_PI            3.14159265358979323846f

enum { CH_RELIABLE = 0, CH_UNRELIABLE = 1, CH_COUNT = 2 };
enum { MODE_DEFUSE = 0, MODE_FFA = 1, MODE_TDM = 2 };
enum { TEAM_T = 0, TEAM_CT = 1 };

enum { HIT_NONE = -1, HIT_HEAD = 0, HIT_CHEST = 1, HIT_STOMACH = 2, HIT_LEG = 3 };
enum { MATCH_PLAYING = 0, MATCH_INTERMISSION = 1 };
enum { RPHASE_FREEZE = 0, RPHASE_LIVE = 1, RPHASE_END = 2 };
enum { BOMB_NONE = 0, BOMB_CARRIED = 1, BOMB_DROPPED = 2, BOMB_PLANTED = 3, BOMB_DEFUSED = 4, BOMB_EXPLODED = 5 };
enum { NADE_HE = 0, NADE_FLASH = 1, NADE_SMOKE = 2, NADE_MOLOTOV = 3 };
enum { NSTATE_FLY = 0, NSTATE_SMOKE = 1, NSTATE_FIRE = 2 };

// Buy item IDs: 1..34 = weapons, 40..45 = gear & utility
enum {
    BUY_KEVLAR  = 40,
    BUY_HELMET  = 41,
    BUY_HE      = 42,
    BUY_FLASH   = 43,
    BUY_SMOKE   = 44,
    BUY_MOLOTOV = 45
};

typedef enum {
    MSG_HELLO = 1,
    MSG_WELCOME,
    MSG_REJECT,
    MSG_INPUT,
    MSG_SNAPSHOT,
    MSG_PLAYER_INFO,
    MSG_SHOT,
    MSG_KILL,
    MSG_MATCH,
    MSG_ROUND,
    MSG_LOADOUT,       // C->S reliable (FFA/TDM/practice free loadout)
    MSG_SWITCH_WEAP,   // C->S reliable (guaranteed 1/2/3/4/Q switch with ack!)
    MSG_BUY_ITEM,      // C->S reliable (CS2 $ economy purchase)
    MSG_THROW_NADE,    // C->S reliable (throw HE / Flash / Smoke)
    MSG_PING,
    MSG_PONG
} MsgType;

enum { REJECT_VERSION = 1, REJECT_FULL = 2 };

enum {
    BTN_FWD     = 1 << 0,
    BTN_BACK    = 1 << 1,
    BTN_LEFT    = 1 << 2,
    BTN_RIGHT   = 1 << 3,
    BTN_JUMP    = 1 << 4,
    BTN_CROUCH  = 1 << 5,
    BTN_WALK    = 1 << 6,
    BTN_FIRE    = 1 << 7,
    BTN_ALTFIRE = 1 << 8,
    BTN_RELOAD  = 1 << 9,
    BTN_USE     = 1 << 10,
    BTN_INSPECT = 1 << 11,
    BTN_DROP    = 1 << 12
};

enum {
    PFLAG_ALIVE    = 1 << 0,
    PFLAG_GROUND   = 1 << 1,
    PFLAG_CROUCH   = 1 << 2,
    PFLAG_RELOAD   = 1 << 3,
    PFLAG_BOT      = 1 << 4,
    PFLAG_HURT     = 1 << 5,
    PFLAG_SCOPED   = 1 << 6,
    PFLAG_HAS_BOMB = 1 << 7
};
#define PFLAG_PROTECT  0x01 // carried in SnapPlayer extra or reused via spawn_prot_ds

#pragma pack(push, 1)
typedef struct { uint8_t type; uint16_t version; char name[NAME_LEN]; } MsgHello;
typedef struct { uint8_t type, player_id, tick_rate, map_index, limit; uint16_t time_limit; uint8_t game_mode; } MsgWelcome;
typedef struct { uint8_t type, reason; } MsgReject;

typedef struct {
    uint8_t  type;
    uint32_t seq;
    uint32_t render_tick;
    uint16_t buttons;
    uint8_t  want_weapon;
    int16_t  yaw, pitch;
    uint8_t  dt_ms;
} MsgInput;

typedef struct { uint8_t type, weapon; uint16_t switch_seq; } MsgSwitchWeap;
typedef struct { uint8_t type, item; } MsgBuyItem;
typedef struct { uint8_t type, nade_type; int16_t yaw, pitch; } MsgThrowNade;

typedef struct {
    uint8_t id, flags, team, hp, weapon, ammo, reserve, kills, deaths;
    int16_t x, y, z, vx, vy, vz, yaw, pitch;
} SnapPlayer;

typedef struct {
    uint8_t type;       // NADE_*
    uint8_t state;      // NSTATE_*
    int16_t x, y, z;
    uint8_t timer_ds;
} SnapNade;

typedef struct {
    uint8_t  type;
    uint32_t tick;
    uint32_t last_input_seq;
    uint16_t time_left_ds;
    uint16_t pickup_mask;
    uint8_t  match_state, game_mode, round_phase, round_num;
    uint8_t  score_t, score_ct;
    uint8_t  bomb_state;
    int8_t   bomb_carrier;
    uint8_t  bomb_site;
    int16_t  bomb_x, bomb_y, bomb_z;
    uint16_t bomb_timer_ds;
    uint8_t  action_prog;
    // Per-recipient CS2 economy, gear, utility, aim-punch & reliable switch ack
    uint16_t buy_time_ds;
    uint16_t local_money;
    uint8_t  local_armor, local_helmet;
    uint8_t  local_pri, local_sec; // owned primary (255=none) & secondary
    uint8_t  local_he, local_flash, local_smoke, local_molotov;
    uint8_t  local_flash_blind;    // 0..255 flashbang blind intensity
    uint8_t  local_prot_ds;        // DM spawn protection remaining tenths of a second
    uint8_t  in_buy_zone;
    uint16_t last_sw_seq;          // server-confirmed switch_seq -> ZERO double-draw glitches!
    uint8_t  local_hit_seq;
    uint8_t  local_hit_zone;
    int16_t  local_hit_yaw;
    uint8_t  nade_count;
    SnapNade nades[MAX_NADES];
    uint8_t  player_count;
    SnapPlayer players[MAX_PLAYERS];
} MsgSnapshot;

typedef struct { uint8_t type, id, active, is_bot, team; char name[NAME_LEN]; } MsgPlayerInfo;
typedef struct { uint8_t type, shooter_id, weapon; int8_t hit_id, hit_zone; int16_t ox, oy, oz, hx, hy, hz; } MsgShot;
typedef struct { uint8_t type, killer_id, victim_id, weapon, headshot; } MsgKill;
typedef struct { uint8_t type, state, winner_id, map_index, game_mode; } MsgMatch;
typedef struct { uint8_t type, event, winner_team, site, round_num; } MsgRound;
typedef struct { uint8_t type, primary, secondary; } MsgLoadout;
typedef struct { uint8_t type; uint32_t client_ms; } MsgPing;
#pragma pack(pop)

static inline float proto_wrap_angle(float a)
{
    while (a > TINY_PI) a -= 2.0f * TINY_PI;
    while (a < -TINY_PI) a += 2.0f * TINY_PI;
    return a;
}
static inline int16_t proto_pack_pos(float v)
{
    float s = v * POS_SCALE;
    if (s > 32767.0f) s = 32767.0f;
    if (s < -32767.0f) s = -32767.0f;
    return (int16_t)(s >= 0.0f ? s + 0.5f : s - 0.5f);
}
static inline float proto_unpack_pos(int16_t v) { return (float)v / POS_SCALE; }
static inline int16_t proto_pack_ang(float rad)
{
    float s = proto_wrap_angle(rad) * ANG_SCALE;
    if (s > 32767.0f) s = 32767.0f;
    if (s < -32767.0f) s = -32767.0f;
    return (int16_t)(s >= 0.0f ? s + 0.5f : s - 0.5f);
}
static inline float proto_unpack_ang(int16_t v) { return (float)v / ANG_SCALE; }

#endif
