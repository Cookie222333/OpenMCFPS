#include "combat.h"

#include <math.h>
#include <stdio.h>
#include "economy.h"
#include "plugin_host.h"
#include "raycast.h"
#include "srv_net.h"

static int pick_spawn(const SrvState *s, int id)
{
    uint8_t want_team = (s->game_mode != MODE_FFA) ? s->players[id].team : 2;
    if (s->game_mode == MODE_DEFUSE) {
        int matches[MAP_MAX_SPAWNS], mn = 0;
        for (int i = 0; i < s->map.spawn_count; i++)
            if (s->map.spawns[i].team == want_team) matches[mn++] = i;
        if (mn > 0) return matches[id % mn];
    }
    int best = id % s->map.spawn_count;
    float best_score = -1e9f;
    for (int i = 0; i < s->map.spawn_count; i++) {
        float min_d = 1e9f;
        for (int p = 0; p < MAX_PLAYERS; p++) {
            if (p == id || !s->players[p].used || !s->players[p].sim.alive) continue;
            if (s->game_mode != MODE_FFA && s->players[p].team == s->players[id].team) continue;
            float dx = s->map.spawns[i].x - s->players[p].sim.x;
            float dz = s->map.spawns[i].z - s->players[p].sim.z;
            if (dx * dx + dz * dz < min_d) min_d = dx * dx + dz * dz;
        }
        float score = min_d + (want_team < 2 && s->map.spawns[i].team == want_team ? 2000.0f : 0.0f);
        if (score > best_score) { best_score = score; best = i; }
    }
    return best;
}

void combat_spawn_player(SrvState *s, int id)
{
    SrvPlayer *p = &s->players[id];
    int sp = pick_spawn(s, id);
    sim_spawn(&p->sim, &s->map.spawns[sp], p->next_primary, p->next_secondary);
    p->respawn_cd = 0.0f;
    p->hurt_timer = 0.0f;
    p->action_t = 0.0f;
    p->drop_cd = 0.0f;
    p->flash_t = 0.0f;
    p->spawn_prot_t = (s->game_mode != MODE_DEFUSE) ? DM_SPAWN_PROT_SEC : 0.0f;
}

void combat_switch_weapon(SrvState *s, int id, uint8_t target_weap)
{
    SrvPlayer *sp = &s->players[id];
    PlayerSim *ps = &sp->sim;
    if (!ps->alive || target_weap >= WEAP_COUNT || target_weap == ps->weapon) return;
    int has_c4 = (s->game_mode == MODE_DEFUSE && s->bomb_state == BOMB_CARRIED && s->bomb_carrier == id);
    int allow = (target_weap == WEAP_KNIFE || target_weap == ps->primary_weap ||
                 target_weap == ps->secondary_weap || (target_weap == WEAP_C4 && has_c4) || sp->is_bot);
    if (!allow) return;
    ps->weapon = target_weap;
    ps->reload_cd = ps->bolt_cd = 0.0f;
    ps->burst_left = ps->scoped = 0;
    ps->fire_cd = (target_weap == WEAP_KNIFE) ? 0.06f : 0.16f;
}

void combat_apply_damage(SrvState *s, int attacker, int victim, int dmg, int weapon, int hit_zone)
{
    SrvPlayer *v = &s->players[victim];
    if (!v->used || !v->sim.alive) return;
    if (v->spawn_prot_t > 0.0f && attacker != victim) return; // DM 8s spawn protection!
    if (s->game_mode != MODE_FFA && attacker >= 0 && attacker != victim && s->players[attacker].team == v->team) return;

    // MC-balanced Armor & Helmet mitigation: helmet ALWAYS mitigates headshots (~0.78x) so big MC heads
    // reward precision without frustrating rifle/deagle insta-taps! (AWP 165*0.78=129 still 1-taps HS!)
    if (v->armor > 0 && weapon != WEAP_KNIFE) {
        if (hit_zone == HIT_HEAD && v->helmet) {
            dmg = (int)(dmg * 0.78f);
            int loss = dmg / 4; if (loss < 2) loss = 2;
            v->armor = (v->armor > loss) ? (uint8_t)(v->armor - loss) : 0;
        } else if (hit_zone == HIT_CHEST || hit_zone == HIT_STOMACH) {
            dmg = (int)(dmg * 0.74f);
            int loss = dmg / 3; if (loss < 2) loss = 2;
            v->armor = (v->armor > loss) ? (uint8_t)(v->armor - loss) : 0;
        }
    }

    v->hurt_timer = 0.28f;
    v->hit_seq++;
    v->hit_is_head = (hit_zone == HIT_HEAD) ? 1 : 0;
    if (attacker >= 0 && attacker < MAX_PLAYERS && s->players[attacker].used) {
        float dx = s->players[attacker].sim.x - v->sim.x;
        float dz = s->players[attacker].sim.z - v->sim.z;
        v->hit_yaw = atan2f(dx, dz);
    }

    if (dmg >= (int)v->sim.hp) {
        v->sim.hp = 0; v->sim.alive = 0; v->deaths++;
        v->respawn_cd = (s->game_mode == MODE_DEFUSE) ? 999.0f : RESPAWN_TIME;
        v->action_t = 0.0f;
        combat_drop_bomb(s, victim);

        if (attacker >= 0 && attacker != victim && s->players[attacker].used) {
            SrvPlayer *ap = &s->players[attacker];
            ap->kills++;
            econ_on_kill(s, attacker, weapon);
            // FFA / TDM kill siphon heal: +15 HP normal, +30 HP headshot!
            if (s->game_mode != MODE_DEFUSE && ap->sim.alive) {
                int heal = (hit_zone == HIT_HEAD) ? 30 : 15;
                int nhp = (int)ap->sim.hp + heal;
                ap->sim.hp = (uint8_t)(nhp > PLAYER_MAX_HP ? PLAYER_MAX_HP : nhp);
            }
            if (s->game_mode == MODE_TDM) {
                if (ap->team == TEAM_T) s->score_t++;
                else s->score_ct++;
            }
        }
        MsgKill k = { MSG_KILL, (uint8_t)attacker, (uint8_t)victim,
                      (uint8_t)weapon, (uint8_t)(hit_zone == HIT_HEAD) };
        srv_broadcast(s, &k, sizeof k, 1);
        plugin_fire_kill(attacker, victim, weapon, hit_zone == HIT_HEAD);
        printf("[server] #%d killed #%d (%s%s)\n", attacker, victim,
               weapon_def(weapon)->code, hit_zone == HIT_HEAD ? " HS" : "");
    } else {
        v->sim.hp = (uint8_t)(v->sim.hp - dmg);
    }
}

static void fire_once(SrvState *s, int id, const InputCmd *in, int heavy_knife)
{
    SrvPlayer *p = &s->players[id];
    p->spawn_prot_t = 0.0f; // firing immediately cancels spawn protection!
    const WeaponDef *w = weapon_def(p->sim.weapon);
    if (w->mode == FMODE_BOMB) return;
    if (w->mode != FMODE_MELEE) p->sim.ammo[p->sim.weapon]--;
    p->sim.fire_cd = heavy_knife ? 0.48f : w->fire_interval;
    if (w->bolt_time > 0.0f) p->sim.bolt_cd = w->bolt_time;
    p->sim.reload_cd = 0.0f;

    float ox = p->sim.x, oy = p->sim.y + sim_eye_h(&p->sim), oz = p->sim.z;
    float hspd = sqrtf(p->sim.vx * p->sim.vx + p->sim.vz * p->sim.vz);
    float spread = weapon_spread_now(p->sim.weapon, hspd, p->sim.on_ground, p->sim.crouched, p->sim.scoped);
    uint32_t seed = s->tick * 31u + (uint32_t)id * 997u + in->seq * 13u;

    int total_dmg[MAX_PLAYERS] = { 0 };
    int best_zone[MAX_PLAYERS];
    for (int i = 0; i < MAX_PLAYERS; i++) best_zone[i] = HIT_NONE;

    for (int pel = 0; pel < w->pellets; pel++) {
        float dx, dy, dz;
        weapon_ray_dir(p->sim.yaw, p->sim.pitch, spread, seed, pel, &dx, &dy, &dz);
        float best_t = raycast_map(&s->map, ox, oy, oz, dx, dy, dz, w->range);
        int hit_id = -1, hit_zone = HIT_NONE;

        for (int j = 0; j < MAX_PLAYERS; j++) {
            if (j == id || !s->players[j].used || !s->players[j].sim.alive) continue;
            if (s->game_mode != MODE_FFA && s->players[j].team == p->team) continue;
            float px = s->players[j].sim.x, py = s->players[j].sim.y, pz = s->players[j].sim.z;
            if (!p->is_bot && in->render_tick > 0)
                lag_comp_sample(&s->lag, in->render_tick, s->tick, j, &px, &py, &pz);
            int hz = HIT_NONE;
            float pt = raycast_player(ox, oy, oz, dx, dy, dz, px, py, pz, s->players[j].sim.crouched, best_t, &hz);
            if (pt >= 0.0f && pt < best_t) { best_t = pt; hit_id = j; hit_zone = hz; }
        }
        if (hit_id >= 0) {
            int dmg;
            if (w->mode == FMODE_MELEE) {
                float fwd_diff = fabsf(proto_wrap_angle(p->sim.yaw - s->players[hit_id].sim.yaw));
                int backstab = (fwd_diff < 1.0f);
                dmg = (heavy_knife && backstab) ? 110 : (heavy_knife ? 65 : 35);
            } else {
                dmg = weapon_damage_zone(p->sim.weapon, best_t, hit_zone);
            }
            total_dmg[hit_id] += dmg;
            if (best_zone[hit_id] == HIT_NONE || hit_zone == HIT_HEAD) best_zone[hit_id] = hit_zone;
        }
        if (w->mode != FMODE_MELEE && (w->pellets == 1 || (pel % 2) == 0 || hit_id >= 0)) {
            MsgShot sh = {
                MSG_SHOT, (uint8_t)id, p->sim.weapon, (int8_t)hit_id, (int8_t)hit_zone,
                proto_pack_pos(ox), proto_pack_pos(oy), proto_pack_pos(oz),
                proto_pack_pos(ox + dx * best_t), proto_pack_pos(oy + dy * best_t), proto_pack_pos(oz + dz * best_t)
            };
            srv_broadcast(s, &sh, sizeof sh, 0);
        }
    }
    for (int j = 0; j < MAX_PLAYERS; j++)
        if (total_dmg[j] > 0) combat_apply_damage(s, id, j, total_dmg[j], p->sim.weapon, best_zone[j]);

    if (w->optic == OPTIC_SNIPER && w->mode == FMODE_BOLT) p->sim.scoped = 0;
}

static void start_reload(PlayerSim *ps)
{
    const WeaponDef *w = weapon_def(ps->weapon);
    if (w->mode == FMODE_MELEE || w->mode == FMODE_BOMB || ps->reload_cd > 0.0f) return;
    if (ps->ammo[ps->weapon] >= w->mag_size || ps->reserve[ps->weapon] == 0) return;
    ps->reload_cd = w->reload_time;
    ps->burst_left = 0; ps->scoped = 0;
}

void combat_step_weapons(SrvState *s, int id, const InputCmd *in)
{
    SrvPlayer *sp = &s->players[id];
    PlayerSim *ps = &sp->sim;
    if (!ps->alive) return;

    float dt = in->dt;
    if (sp->spawn_prot_t > 0.0f && (sp->spawn_prot_t -= dt) < 0.0f) sp->spawn_prot_t = 0.0f;
    if (ps->fire_cd > 0.0f) ps->fire_cd -= dt;
    if (ps->bolt_cd > 0.0f && (ps->bolt_cd -= dt) < 0.0f) ps->bolt_cd = 0.0f;
    if (ps->reload_cd > 0.0f) {
        ps->reload_cd -= dt;
        if (ps->reload_cd <= 0.0f) {
            ps->reload_cd = 0.0f;
            const WeaponDef *w = weapon_def(ps->weapon);
            int need = (int)w->mag_size - (int)ps->ammo[ps->weapon];
            int take = need < (int)ps->reserve[ps->weapon] ? need : (int)ps->reserve[ps->weapon];
            ps->ammo[ps->weapon] = (uint8_t)(ps->ammo[ps->weapon] + take);
            ps->reserve[ps->weapon] = (uint8_t)(ps->reserve[ps->weapon] - take);
        }
    }

    if (in->want_weapon < WEAP_COUNT) combat_switch_weapon(s, id, in->want_weapon);
    if ((in->buttons & BTN_DROP) && s->round_phase != RPHASE_FREEZE) combat_drop_bomb(s, id);

    const WeaponDef *w = weapon_def(ps->weapon);
    ps->scoped = (w->can_scope && (in->buttons & BTN_ALTFIRE) && ps->reload_cd <= 0.0f && ps->bolt_cd <= 0.0f) ? 1 : 0;
    if (in->buttons & BTN_RELOAD) start_reload(ps);
    if (w->mode == FMODE_BOMB) return;

    if (ps->burst_left > 0 && ps->fire_cd <= 0.0f && ps->reload_cd <= 0.0f) {
        if (ps->ammo[ps->weapon] > 0) {
            fire_once(s, id, in, 0);
            if (--ps->burst_left == 0) ps->fire_cd = 0.32f;
        } else { ps->burst_left = 0; start_reload(ps); }
        return;
    }

    int fire_now = (in->buttons & BTN_FIRE) != 0;
    int alt_now = (w->mode == FMODE_MELEE && (in->buttons & BTN_ALTFIRE) != 0);
    int trigger = alt_now || (fire_now && (w->mode == FMODE_AUTO || !ps->prev_fire));
    ps->prev_fire = (uint8_t)fire_now;

    if (trigger && ps->fire_cd <= 0.0f && ps->reload_cd <= 0.0f && s->round_phase != RPHASE_FREEZE) {
        if (w->mode == FMODE_MELEE || ps->ammo[ps->weapon] > 0) {
            fire_once(s, id, in, alt_now);
            if (w->mode == FMODE_BURST && ps->ammo[ps->weapon] > 0) ps->burst_left = 2;
        } else start_reload(ps);
    }
}
