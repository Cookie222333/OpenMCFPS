#include "economy.h"

#include <stdio.h>
#include "weapons.h"

static void add_money(SrvPlayer *p, int delta)
{
    int m = (int)p->money + delta;
    if (m < 0) m = 0;
    if (m > MAX_MONEY) m = MAX_MONEY;
    p->money = (uint16_t)m;
}

void econ_init_player(SrvState *s, int id)
{
    SrvPlayer *p = &s->players[id];
    p->money = START_MONEY;
    p->armor = 0;
    p->helmet = 0;
    p->nades[0] = p->nades[1] = p->nades[2] = p->nades[3] = 0;
    p->flash_t = 0.0f;
    p->spawn_prot_t = (s->game_mode != MODE_DEFUSE) ? DM_SPAWN_PROT_SEC : 0.0f;
    if (s->game_mode == MODE_DEFUSE) {
        p->next_primary = 255; // Pistol round: must earn money to buy rifles/AWP!
        p->next_secondary = (p->team == TEAM_CT) ? WEAP_USPS : WEAP_GLOCK;
    } else {
        if (!weapon_is_primary(p->next_primary)) p->next_primary = WEAP_AK47;
        if (!weapon_is_secondary(p->next_secondary)) p->next_secondary = WEAP_GLOCK;
    }
}

void econ_reset_half(SrvState *s)
{
    s->loss_streak[0] = s->loss_streak[1] = 0;
    for (int i = 0; i < MAX_PLAYERS; i++)
        if (s->players[i].used) econ_init_player(s, i);
}

void econ_on_kill(SrvState *s, int attacker, int weapon)
{
    if (s->game_mode != MODE_DEFUSE || attacker < 0 || attacker >= MAX_PLAYERS) return;
    if (!s->players[attacker].used) return;
    add_money(&s->players[attacker], (int)weapon_def(weapon)->kill_reward);
}

void econ_on_plant(SrvState *s, int planter)
{
    if (s->game_mode != MODE_DEFUSE || planter < 0 || planter >= MAX_PLAYERS) return;
    if (s->players[planter].used) add_money(&s->players[planter], 300);
    s->bomb_planted_this_round = 1;
}

void econ_on_round_end(SrvState *s, uint8_t win_team, uint8_t evt)
{
    if (s->game_mode != MODE_DEFUSE) return;
    uint8_t lose_team = (win_team == TEAM_T) ? TEAM_CT : TEAM_T;
    int win_pay = (evt == 3 || evt == 4) ? 3500 : 3250;
    int lose_pay = 1400 + (int)s->loss_streak[lose_team] * 500;
    if (lose_pay > 3400) lose_pay = 3400;

    if (s->loss_streak[lose_team] < 4) s->loss_streak[lose_team]++;
    if (s->loss_streak[win_team] > 0)  s->loss_streak[win_team]--;

    for (int i = 0; i < MAX_PLAYERS; i++) {
        SrvPlayer *p = &s->players[i];
        if (!p->used) continue;
        if (p->team == win_team) {
            add_money(p, win_pay);
        } else {
            add_money(p, lose_pay);
            if (p->team == TEAM_T && s->bomb_planted_this_round) add_money(p, 600);
        }
        // Surviving players keep their bought primary & gear into next round; dead players reset to sidearm!
        if (!p->sim.alive) {
            p->next_primary = 255;
            p->next_secondary = (p->team == TEAM_CT) ? WEAP_USPS : WEAP_GLOCK;
            p->armor = 0; p->helmet = 0;
            p->nades[0] = p->nades[1] = p->nades[2] = p->nades[3] = 0;
        }
    }
}

void econ_buy_item(SrvState *s, int id, uint8_t item)
{
    SrvPlayer *p = &s->players[id];
    if (!p->used || !p->sim.alive) return;

    int free_mode = (s->game_mode != MODE_DEFUSE);
    if (!free_mode) {
        if (s->buy_timer <= 0.0f) return;
        if (!map_in_buy_zone(&s->map, p->team, p->sim.x, p->sim.z)) return;
    }

    if (item == BUY_KEVLAR) {
        int cost = free_mode ? 0 : PRICE_KEVLAR;
        if (p->armor >= 100 || p->money < cost) return;
        p->money = (uint16_t)(p->money - cost);
        p->armor = 100;
        return;
    }
    if (item == BUY_HELMET) {
        int cost = free_mode ? 0 : (p->armor >= 100 ? (PRICE_HELMET - PRICE_KEVLAR) : PRICE_HELMET);
        if ((p->armor >= 100 && p->helmet) || p->money < cost) return;
        p->money = (uint16_t)(p->money - cost);
        p->armor = 100; p->helmet = 1;
        return;
    }
    if (item >= BUY_HE && item <= BUY_MOLOTOV) {
        int idx = item - BUY_HE;
        static const uint16_t NP[4] = { PRICE_HE, PRICE_FLASH, PRICE_SMOKE, PRICE_MOLOTOV };
        static const uint8_t  MAXN[4] = { 1, 2, 1, 1 }; // CS2 rule: max 4 total, Flash max 2, others max 1 each!
        int total = p->nades[0] + p->nades[1] + p->nades[2] + p->nades[3];
        int cost = free_mode ? 0 : NP[idx];
        if (total >= MAX_TOTAL_NADES || p->nades[idx] >= MAXN[idx] || p->money < cost) return;
        p->money = (uint16_t)(p->money - cost);
        p->nades[idx]++;
        return;
    }

    if (weapon_is_primary(item)) {
        const WeaponDef *w = weapon_def(item);
        int cost = free_mode ? 0 : w->price;
        if (p->sim.primary_weap == item && p->next_primary == item) return;
        if (p->money < cost) return;
        p->money = (uint16_t)(p->money - cost);
        p->next_primary = item;
        p->sim.primary_weap = item;
        p->sim.weapon = item;
        p->sim.ammo[item] = w->mag_size;
        p->sim.reserve[item] = w->max_reserve;
        p->sim.reload_cd = p->sim.bolt_cd = 0.0f;
        p->sim.scoped = 0;
    } else if (weapon_is_secondary(item)) {
        const WeaponDef *w = weapon_def(item);
        int cost = free_mode ? 0 : w->price;
        if (p->sim.secondary_weap == item) return;
        if (p->money < cost) return;
        p->money = (uint16_t)(p->money - cost);
        p->next_secondary = item;
        p->sim.secondary_weap = item;
        if (p->next_primary == 255) p->sim.weapon = item;
        p->sim.ammo[item] = w->mag_size;
        p->sim.reserve[item] = w->max_reserve;
        p->sim.reload_cd = 0.0f;
    }
}

void econ_bot_auto_buy(SrvState *s, int id)
{
    if (s->game_mode != MODE_DEFUSE) return;
    SrvPlayer *p = &s->players[id];
    if (!p->used || !p->is_bot || !p->sim.alive) return;
    if (p->money >= 3900) {
        econ_buy_item(s, id, BUY_HELMET);
        econ_buy_item(s, id, (p->team == TEAM_T) ? WEAP_AK47 : WEAP_M4A1S);
        econ_buy_item(s, id, BUY_HE);
    } else if (p->money >= 2000) {
        econ_buy_item(s, id, BUY_KEVLAR);
        econ_buy_item(s, id, WEAP_MP9);
    } else if (p->money >= 700) {
        econ_buy_item(s, id, BUY_KEVLAR);
    }
}
