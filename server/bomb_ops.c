#include "combat.h"

#include <math.h>
#include <stdio.h>
#include "economy.h"
#include "plugin_host.h"
#include "srv_net.h"

void combat_drop_bomb(SrvState *s, int id)
{
    if (s->game_mode != MODE_DEFUSE || s->bomb_state != BOMB_CARRIED || s->bomb_carrier != id) return;
    SrvPlayer *p = &s->players[id];
    float fx = sinf(p->sim.yaw), fz = cosf(p->sim.yaw);
    float bx = p->sim.x + fx * 1.1f, bz = p->sim.z + fz * 1.1f;
    int gx = (int)floorf(bx / MAP_CELL_SIZE), gz = (int)floorf(bz / MAP_CELL_SIZE);
    float out_y = p->sim.y;
    if (!map_is_walkable_step(&s->map, gx, gz, p->sim.y, &out_y)) {
        bx = p->sim.x; bz = p->sim.z; out_y = p->sim.y;
    }
    s->bomb_state = BOMB_DROPPED;
    s->bomb_carrier = -1;
    s->bomb_x = bx; s->bomb_y = out_y + 0.12f; s->bomb_z = bz;
    p->drop_cd = 1.2f;
    p->action_t = 0.0f;
    if (p->sim.weapon == WEAP_C4) p->sim.weapon = (p->sim.primary_weap < WEAP_COUNT) ? p->sim.primary_weap : p->sim.secondary_weap;
}

void combat_step_bomb(SrvState *s, int id, const InputCmd *in)
{
    if (s->game_mode != MODE_DEFUSE || s->round_phase != RPHASE_LIVE) return;
    SrvPlayer *p = &s->players[id];
    if (!p->used || !p->sim.alive) return;

    if (s->bomb_state == BOMB_DROPPED && p->team == TEAM_T && p->drop_cd <= 0.0f) {
        float dx = p->sim.x - s->bomb_x, dz = p->sim.z - s->bomb_z;
        if (dx * dx + dz * dz < 2.25f) {
            s->bomb_state = BOMB_CARRIED; s->bomb_carrier = (int8_t)id;
        }
    }

    int plant_btn = ((in->buttons & BTN_USE) != 0) ||
                    (p->sim.weapon == WEAP_C4 && (in->buttons & BTN_FIRE) != 0);
    if (p->team == TEAM_T && s->bomb_state == BOMB_CARRIED && s->bomb_carrier == id && plant_btn) {
        int site = map_in_bomb_site(&s->map, p->sim.x, p->sim.y, p->sim.z);
        if (site >= 0) {
            p->sim.weapon = WEAP_C4;
            p->action_site = site;
            p->action_t += in->dt;
            p->sim.vx *= 0.15f; p->sim.vz *= 0.15f;
            int prog = (int)(p->action_t / BOMB_PLANT_TIME * 255.0f);
            s->action_prog = (uint8_t)(prog > 255 ? 255 : prog);
            if (p->action_t >= BOMB_PLANT_TIME) {
                s->bomb_state = BOMB_PLANTED; s->bomb_carrier = -1; s->bomb_site = (uint8_t)site;
                s->bomb_x = p->sim.x; s->bomb_y = p->sim.y + 0.08f; s->bomb_z = p->sim.z;
                s->bomb_timer = BOMB_FUSE_TIME; s->match_timer = BOMB_FUSE_TIME;
                p->action_t = 0.0f; s->action_prog = 0;
                p->sim.weapon = (p->sim.primary_weap < WEAP_COUNT) ? p->sim.primary_weap : p->sim.secondary_weap;
                econ_on_plant(s, id);
                MsgRound mr = { MSG_ROUND, 2, 255, (uint8_t)site, s->round_num };
                srv_broadcast(s, &mr, sizeof mr, 1);
                plugin_fire_bomb(OMC_BOMB_PLANTED, id, site);
                printf("[server] BOMB PLANTED at site %c!\n", site == 0 ? 'A' : 'B');
            }
            return;
        }
    } else if (p->team == TEAM_CT && s->bomb_state == BOMB_PLANTED && (in->buttons & BTN_USE)) {
        float dx = p->sim.x - s->bomb_x, dz = p->sim.z - s->bomb_z;
        if (dx * dx + dz * dz < 4.8f) {
            p->action_t += in->dt;
            p->sim.vx *= 0.15f; p->sim.vz *= 0.15f;
            int prog = (int)(p->action_t / BOMB_DEFUSE_TIME * 255.0f);
            s->action_prog = (uint8_t)(prog > 255 ? 255 : prog);
            if (p->action_t >= BOMB_DEFUSE_TIME) {
                s->bomb_state = BOMB_DEFUSED;
                p->action_t = 0.0f; s->action_prog = 0;
                MsgRound mr = { MSG_ROUND, 3, TEAM_CT, s->bomb_site, s->round_num };
                srv_broadcast(s, &mr, sizeof mr, 1);
                plugin_fire_bomb(OMC_BOMB_DEFUSED, id, s->bomb_site);
                printf("[server] BOMB DEFUSED!\n");
            }
            return;
        }
    }
    p->action_t = 0.0f;
}

void combat_step_pickups(SrvState *s)
{
    if (s->game_mode == MODE_DEFUSE) return;
    for (int i = 0; i < s->map.pickup_count && i < MAX_PICKUPS; i++) {
        if (s->pickups[i].respawn_cd > 0.0f) {
            if ((s->pickups[i].respawn_cd -= TICK_DT) < 0.0f) s->pickups[i].respawn_cd = 0.0f;
            continue;
        }
        const MapPickup *pk = &s->map.pickups[i];
        for (int p = 0; p < MAX_PLAYERS; p++) {
            PlayerSim *ps = &s->players[p].sim;
            if (!s->players[p].used || !ps->alive) continue;
            float dx = ps->x - pk->x, dz = ps->z - pk->z;
            if (dx * dx + dz * dz > 1.2f * 1.2f || fabsf(ps->y - pk->y) > 1.5f) continue;
            if (pk->type == PICKUP_HEALTH && ps->hp < PLAYER_MAX_HP) {
                int nhp = (int)ps->hp + 35;
                ps->hp = (uint8_t)(nhp > PLAYER_MAX_HP ? PLAYER_MAX_HP : nhp);
                s->pickups[i].respawn_cd = 12.0f; break;
            } else if (pk->type == PICKUP_AMMO) {
                int took = 0;
                for (int w = 1; w <= WEAP_SCAR20; w++)
                    if (ps->reserve[w] < weapon_def(w)->max_reserve) { ps->reserve[w] = weapon_def(w)->max_reserve; took = 1; }
                if (took) { s->pickups[i].respawn_cd = 10.0f; break; }
            }
        }
    }
}
