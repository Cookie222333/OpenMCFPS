#include "game_client.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include "audio.h"
#include "fx.h"
#include "gc_offline.h"
#include "lang.h"
#include "net_client.h"
#include "remote_interp.h"

#define HIST_CAP 64

static InputCmd cmd_hist[HIST_CAP];
static uint32_t next_seq = 1;
static float    tick_acc, prev_x, prev_y, prev_z, err_x, err_y, err_z, beep_cd;
static double   client_time;
static uint8_t  prev_hp = 100;
static int      first_snap = 1;
static uint16_t latched_btns = 0;

static void reset_common(ClientWorld *w, int map_idx, uint8_t pri, uint8_t sec)
{
    memset(w, 0, sizeof *w); memset(cmd_hist, 0, sizeof cmd_hist); rinterp_reset();
    map_load(&w->map, map_idx);
    sim_spawn(&w->local, &w->map.spawns[0], pri, sec);
    w->cam_yaw = w->local.yaw; w->last_weapon = WEAP_KNIFE;
    prev_x = w->local.x; prev_y = w->local.y; prev_z = w->local.z;
    err_x = err_y = err_z = tick_acc = beep_cd = 0.0f;
    next_seq = 1; client_time = 0.0; first_snap = 1; latched_btns = 0;
    w->pickup_mask = 0xFFFF; w->limit = DEFAULT_ROUND_LIM; w->winner_id = 255; prev_hp = PLAYER_MAX_HP;
    w->round_phase = RPHASE_LIVE; w->bomb_carrier = -1; w->server_tick_rate = TICK_RATE;
    w->buy_time = 999.0f; w->money = 16000; w->in_buy_zone = 1;
    w->nades_inv[0] = 1; w->nades_inv[1] = 1; w->nades_inv[2] = 1; w->nades_inv[3] = 1;
    w->held_nade = -1;
}

void gc_init_offline(ClientWorld *w, int map_idx, uint8_t pri, uint8_t sec)
{
    reset_common(w, map_idx, pri, sec);
    w->game_mode = MODE_FFA; w->players[0].active = w->players[0].alive = 1;
    snprintf(w->players[0].name, NAME_LEN, "Practice");
    if (map_idx == 1) gc_spawn_aim_botz(w);
}

void gc_init_online(ClientWorld *w, int map_idx, uint8_t pri, uint8_t sec)
{
    reset_common(w, map_idx, pri, sec);
    w->online = 1; w->my_id = -1; w->money = START_MONEY;
    w->nades_inv[0] = w->nades_inv[1] = w->nades_inv[2] = w->nades_inv[3] = 0;
}

void gc_request_switch(ClientWorld *w, uint8_t target)
{
    if (!w->local.alive || target >= WEAP_COUNT || (target == w->local.weapon && w->held_nade < 0)) return;
    w->held_nade = -1;
    int has_pri = (w->local.primary_weap < WEAP_COUNT);
    int valid = (target == WEAP_KNIFE || (has_pri && target == w->local.primary_weap) ||
                 target == w->local.secondary_weap || (target == WEAP_C4 && w->has_bomb));
    if (!valid) return;

    w->last_weapon = w->local.weapon; w->local.weapon = target;
    w->local.reload_cd = w->local.bolt_cd = 0.0f;
    w->reloading = 0; w->reload_t = w->bolt_t = w->ads_blend = 0.0f;
    w->scope_stage = 0; w->equip_t = 1.0f; w->inspect_t = w->swing_t = 0.0f;
    audio_play(SFX_CLICK, 0.35f);
    if (w->online && net_state() == NET_CONNECTED) net_send_switch_weap(target, ++w->local_sw_seq);
}

static void reconcile_local(ClientWorld *w, const MsgSnapshot *sn, const SnapPlayer *sp,
                            float sx, float sy, float sz, float svx, float svy, float svz, float syaw, float spitch)
{
    int alive_now = (sp->flags & PFLAG_ALIVE) != 0;
    if (alive_now && sn->local_hit_seq != w->last_hit_seq) {
        w->last_hit_seq = sn->local_hit_seq;
        w->hurt_t = sn->local_hit_zone ? 0.55f : 0.32f;
        w->flinch_hs = sn->local_hit_zone ? 1 : 0; w->flinch_amp = sn->local_hit_zone ? 0.095f : 0.032f;
        w->flinch_t = sn->local_hit_zone ? 0.34f : 0.18f; w->flinch_dir_yaw = proto_unpack_ang(sn->local_hit_yaw);
        audio_play(sn->local_hit_zone ? SFX_HEADSHOT : SFX_HURT, sn->local_hit_zone ? 0.95f : 0.80f);
    } else if (alive_now && sp->hp < prev_hp) {
        w->hurt_t = 0.30f; w->flinch_amp = 0.028f; w->flinch_t = 0.16f;
        audio_play(SFX_HURT, 0.75f);
    }
    prev_hp = sp->hp;

    int was_alive = w->local.alive;
    w->my_team = sp->team; w->has_bomb = (sp->flags & PFLAG_HAS_BOMB) != 0;
    w->local.alive = (uint8_t)alive_now; w->local.hp = sp->hp;
    w->local.primary_weap = sn->local_pri; w->local.secondary_weap = sn->local_sec;
    if (sn->last_sw_seq == w->local_sw_seq) {
        uint8_t sw = sp->weapon < WEAP_COUNT ? sp->weapon : w->local.secondary_weap;
        if (sw != w->local.weapon) { w->last_weapon = w->local.weapon; w->local.weapon = sw; w->equip_t = 1.0f; w->scope_stage = 0; }
    }
    if (sp->weapon < WEAP_COUNT) { w->local.ammo[sp->weapon] = sp->ammo; w->local.reserve[sp->weapon] = sp->reserve; }
    w->reloading = (sp->flags & PFLAG_RELOAD) != 0;
    if (!w->reloading) w->reload_t = 0.0f;
    if (!alive_now) { w->scope_stage = 0; w->ads_blend = 0.0f; }

    float old_x = w->local.x, old_y = w->local.y, old_z = w->local.z;
    PlayerSim auth = w->local;
    auth.x = sx; auth.y = sy; auth.z = sz; auth.vx = svx; auth.vy = svy; auth.vz = svz;
    auth.on_ground = (sp->flags & PFLAG_GROUND) != 0;
    auth.crouched = (sp->flags & PFLAG_CROUCH) != 0;
    if (w->round_phase != RPHASE_FREEZE) {
        for (uint32_t q = sn->last_input_seq + 1; next_seq > q && next_seq - (sn->last_input_seq + 1) < HIST_CAP; q++)
            if (cmd_hist[q % HIST_CAP].seq == q) sim_step_move(&auth, &cmd_hist[q % HIST_CAP], &w->map);
    }
    float dx = old_x - auth.x, dy = old_y - auth.y, dz = old_z - auth.z;
    float dist = sqrtf(dx * dx + dy * dy + dz * dz);
    w->recon_err_m = dist;
    if (first_snap || (!was_alive && alive_now) || dist > 2.5f) {
        w->local = auth; prev_x = auth.x; prev_y = auth.y; prev_z = auth.z; err_x = err_y = err_z = 0.0f;
        if (first_snap || (!was_alive && alive_now)) { w->cam_yaw = syaw; w->cam_pitch = spitch; }
        first_snap = 0;
    } else if (dist > 0.05f) { w->local = auth; err_x += dx; err_y += dy; err_z += dz; }
}

static void apply_snapshot(ClientWorld *w, const MsgSnapshot *sn)
{
    w->server_tick = sn->tick; w->time_left = (float)sn->time_left_ds * 0.1f;
    w->match_state = sn->match_state; w->game_mode = sn->game_mode;
    w->round_phase = sn->round_phase; w->round_num = sn->round_num;
    w->score_t = sn->score_t; w->score_ct = sn->score_ct;
    w->bomb_state = sn->bomb_state; w->bomb_carrier = sn->bomb_carrier; w->bomb_site = sn->bomb_site;
    w->bomb_x = proto_unpack_pos(sn->bomb_x); w->bomb_y = proto_unpack_pos(sn->bomb_y); w->bomb_z = proto_unpack_pos(sn->bomb_z);
    w->bomb_timer = (float)sn->bomb_timer_ds * 0.1f; w->action_prog = sn->action_prog;
    w->buy_time = (float)sn->buy_time_ds * 0.1f; w->in_buy_zone = sn->in_buy_zone;
    w->money = sn->local_money; w->armor = sn->local_armor; w->helmet = sn->local_helmet;
    w->nades_inv[0] = sn->local_he; w->nades_inv[1] = sn->local_flash;
    w->nades_inv[2] = sn->local_smoke; w->nades_inv[3] = sn->local_molotov;
    w->flash_blind = (float)sn->local_flash_blind / 255.0f;
    w->spawn_prot_t = (float)sn->local_prot_ds * 0.1f;
    w->pickup_mask = sn->pickup_mask;

    w->nade_count = sn->nade_count < MAX_NADES ? sn->nade_count : MAX_NADES;
    for (int i = 0; i < MAX_NADES; i++) {
        if (i < w->nade_count) {
            w->nades[i].active = 1; w->nades[i].type = sn->nades[i].type; w->nades[i].state = sn->nades[i].state;
            w->nades[i].x = proto_unpack_pos(sn->nades[i].x);
            w->nades[i].y = proto_unpack_pos(sn->nades[i].y);
            w->nades[i].z = proto_unpack_pos(sn->nades[i].z);
            w->nades[i].timer = (float)sn->nades[i].timer_ds * 0.1f;
        } else w->nades[i].active = 0;
    }

    int seen[MAX_PLAYERS] = { 0 };
    for (int i = 0; i < sn->player_count && i < MAX_PLAYERS; i++) {
        const SnapPlayer *sp = &sn->players[i];
        if (sp->id >= MAX_PLAYERS) continue;
        seen[sp->id] = 1;
        ViewPlayer *vp = &w->players[sp->id];
        int was_g = vp->on_ground;
        vp->active = 1; vp->alive = (sp->flags & PFLAG_ALIVE) != 0;
        vp->is_bot = (sp->flags & PFLAG_BOT) != 0; vp->hurt = (sp->flags & PFLAG_HURT) != 0;
        vp->crouched = (sp->flags & PFLAG_CROUCH) != 0; vp->has_bomb = (sp->flags & PFLAG_HAS_BOMB) != 0;
        vp->reloading = (sp->flags & PFLAG_RELOAD) != 0; vp->on_ground = (sp->flags & PFLAG_GROUND) != 0;
        if (!was_g && vp->on_ground) vp->land_squish = 1.0f;
        vp->team = sp->team; vp->hp = sp->hp; vp->weapon = sp->weapon;
        vp->ammo = sp->ammo; vp->reserve = sp->reserve; vp->kills = sp->kills; vp->deaths = sp->deaths;
        const NetRosterEntry *re = net_roster(sp->id);
        if (re && re->active && re->name[0]) snprintf(vp->name, NAME_LEN, "%s", re->name);

        float sx = proto_unpack_pos(sp->x), sy = proto_unpack_pos(sp->y), sz = proto_unpack_pos(sp->z);
        float syaw = proto_unpack_ang(sp->yaw), spitch = proto_unpack_ang(sp->pitch);
        if ((int)sp->id == w->my_id) {
            reconcile_local(w, sn, sp, sx, sy, sz,
                            proto_unpack_pos(sp->vx), proto_unpack_pos(sp->vy), proto_unpack_pos(sp->vz), syaw, spitch);
        } else {
            float vx = proto_unpack_pos(sp->vx), vz = proto_unpack_pos(sp->vz);
            float spd = sqrtf(vx * vx + vz * vz);
            vp->speed01 = spd > 6.5f ? 1.0f : spd / 6.5f;
            float rx = -cosf(syaw), rz = sinf(syaw);
            vp->strafe_lean = (vx * rx + vz * rz) / 6.8f;
            rinterp_push(sp->id, client_time, sn->tick, sx, sy, sz, syaw, spitch, vp->alive);
        }
    }
    for (int i = 0; i < MAX_PLAYERS; i++) if (!seen[i]) { w->players[i].active = 0; rinterp_clear(i); }
}

static void show_banner(ClientWorld *w, const char *txt, float ttl)
{
    snprintf(w->banner_text, sizeof w->banner_text, "%s", txt); w->banner_t = ttl;
}

static void drain_net(ClientWorld *w)
{
    MsgWelcome wel;
    if (net_take_welcome(&wel)) {
        w->my_id = wel.player_id; w->limit = wel.limit; w->game_mode = wel.game_mode;
        w->server_tick_rate = wel.tick_rate > 0 ? wel.tick_rate : TICK_RATE;
        map_load(&w->map, wel.map_index);
        if (w->game_mode != MODE_DEFUSE)
            net_send_loadout(w->local.primary_weap, w->local.secondary_weap);
        first_snap = 1;
    }
    MsgMatch mm;
    while (net_pop_match(&mm)) {
        w->match_state = mm.state; w->winner_id = mm.winner_id; w->game_mode = mm.game_mode;
        if (mm.state == MATCH_PLAYING && mm.map_index != w->map.index) { map_load(&w->map, mm.map_index); rinterp_reset(); first_snap = 1; }
    }
    MsgRound mr;
    while (net_pop_round(&mr)) {
        if (mr.event == 0) { first_snap = 1; w->scope_stage = 0; w->ads_blend = 0.0f; }
        else if (mr.event == 2) { show_banner(w, L(STR_HUD_BOMB_PLANTED), 3.0f); audio_play(SFX_PLANT, 0.9f); }
        else if (mr.event == 3) { show_banner(w, L(STR_HUD_BOMB_DEFUSED), 3.5f); audio_play(SFX_DEFUSE, 0.9f); }
        else if (mr.event == 4) { show_banner(w, L(STR_HUD_BOMB_EXPLODED), 3.5f); audio_play(SFX_EXPLODE, 1.0f); }
        else if (mr.event == 5) show_banner(w, L(mr.winner_team == TEAM_T ? STR_HUD_T_WIN : STR_HUD_CT_WIN), 3.5f);
        else if (mr.event == 6) show_banner(w, L(STR_HUD_HALFTIME), 4.0f);
    }
    MsgSnapshot sn; while (net_pop_snapshot(&sn)) apply_snapshot(w, &sn);
    MsgShot sh;
    while (net_pop_shot(&sh)) {
        float ox = proto_unpack_pos(sh.ox), oz = proto_unpack_pos(sh.oz);
        float hx = proto_unpack_pos(sh.hx), hy = proto_unpack_pos(sh.hy), hz = proto_unpack_pos(sh.hz);
        if (sh.hit_id < 0) { fx_push_decal(w, hx, hy, hz); fx_spawn_burst(w, hx, hy, hz, 4, 215, 195, 160, 0.035f); }
        else fx_spawn_burst(w, hx, hy, hz, 7, 255, 185, 80, 0.048f);
        if ((int)sh.shooter_id == w->my_id) {
            gc_trigger_gun_shake(w, sh.weapon);
            const WeaponDef *wd = weapon_def(sh.weapon);
            if (wd->bolt_time > 0.0f) { w->bolt_t = 1.0f; audio_play(SFX_BOLT, 0.55f); }
            if (wd->optic == OPTIC_SNIPER) w->scope_stage = 0;
            audio_play_weapon(sh.weapon, 0.78f);
            if (sh.hit_id >= 0) {
                w->hit_t = 0.20f; w->hit_hs = (sh.hit_zone == HIT_HEAD);
                audio_play(w->hit_hs ? SFX_HEADSHOT : SFX_HIT, 0.85f);
            }
        } else {
            float d = sqrtf((ox-w->local.x)*(ox-w->local.x) + (oz-w->local.z)*(oz-w->local.z));
            float vol = 0.68f / (1.0f + d * 0.06f);
            if (vol > 0.04f) audio_play_weapon(sh.weapon, vol);
        }
    }
    MsgKill kl;
    while (net_pop_kill(&kl)) {
        const char *kn = (kl.killer_id < MAX_PLAYERS && w->players[kl.killer_id].name[0]) ? w->players[kl.killer_id].name : "?";
        const char *vn = (kl.victim_id < MAX_PLAYERS && w->players[kl.victim_id].name[0]) ? w->players[kl.victim_id].name : "?";
        char buf[96];
        snprintf(buf, sizeof buf, "%s [%s%s%s] %s", kn, lang_weapon_name(kl.weapon),
                 kl.headshot ? "·" : "", kl.headshot ? L(STR_HUD_HS) : "", vn);
        fx_push_feed(w, buf);
        if ((int)kl.killer_id == w->my_id) audio_play(SFX_KILL, 0.9f);
    }
}

void gc_update(ClientWorld *w, float dt, uint16_t buttons, float yaw, float pitch)
{
    if (dt > 0.1f) dt = 0.1f;
    client_time += dt;
    w->sway_x += proto_wrap_angle(yaw - w->cam_yaw) * 0.65f;
    w->sway_y += (pitch - w->cam_pitch) * 0.65f;
    if (w->sway_x > 0.12f) w->sway_x = 0.12f; if (w->sway_x < -0.12f) w->sway_x = -0.12f;
    if (w->sway_y > 0.10f) w->sway_y = 0.10f; if (w->sway_y < -0.10f) w->sway_y = -0.10f;

    w->cam_yaw = proto_wrap_angle(yaw);
    w->cam_pitch = pitch < -1.48f ? -1.48f : (pitch > 1.48f ? 1.48f : pitch);
    if (buttons & BTN_INSPECT) w->inspect_t = 1.0f;
    if ((buttons & (BTN_FIRE | BTN_RELOAD)) || w->scope_stage > 0) w->inspect_t = 0.0f;
    uint16_t lm = BTN_DROP | BTN_RELOAD | BTN_JUMP | BTN_FIRE | (w->local.weapon == WEAP_KNIFE ? BTN_ALTFIRE : 0);
    latched_btns |= (buttons & lm);
    if (w->online) drain_net(w);
    if (w->local.weapon == WEAP_KNIFE && (buttons & (BTN_FIRE | BTN_ALTFIRE)) && w->swing_t <= 0.05f && (w->online || w->local.fire_cd <= 0.02f)) {
        w->inspect_t = w->equip_t = 0.0f; w->swing_t = 1.0f; w->swing_heavy = (buttons & BTN_ALTFIRE) != 0; audio_play_weapon(WEAP_KNIFE, 0.72f);
    }
    tick_acc += dt;
    while (tick_acc >= TICK_DT) {
        tick_acc -= TICK_DT;
        prev_x = w->local.x; prev_y = w->local.y; prev_z = w->local.z;
        int was_g = w->local.on_ground;
        w->local.scoped = (w->scope_stage > 0) ? 1 : 0;
        uint16_t send_btns = (uint16_t)(buttons | latched_btns); latched_btns = 0;
        InputCmd cmd = { next_seq++, w->render_tick, send_btns, 255, w->cam_yaw, w->cam_pitch, TICK_DT };
        if (w->match_state == MATCH_PLAYING) {
            if (w->round_phase != RPHASE_FREEZE) {
                sim_step_move(&w->local, &cmd, &w->map);
                if (!was_g && w->local.on_ground) { w->land_drop = 1.0f; audio_play(SFX_JUMP, 0.62f); }
            }
            if (!w->online) gc_step_offline_weapon(w, &cmd);
        }
        cmd_hist[cmd.seq % HIST_CAP] = cmd;
        if (w->online && net_state() == NET_CONNECTED) {
            MsgInput mi = { MSG_INPUT, cmd.seq, cmd.render_tick, cmd.buttons, 255,
                            proto_pack_ang(cmd.yaw), proto_pack_ang(cmd.pitch), (uint8_t)(TICK_DT * 1000.0f) };
            net_send_input(&mi);
        }
    }

    float alpha = tick_acc / TICK_DT, decay = expf(-14.0f * dt);
    err_x *= decay; err_y *= decay; err_z *= decay;
    w->cam_x = prev_x + (w->local.x - prev_x) * alpha + err_x;
    w->cam_y = prev_y + (w->local.y - prev_y) * alpha + err_y + sim_eye_h(&w->local);
    w->cam_z = prev_z + (w->local.z - prev_z) * alpha + err_z;
    if (!w->online) { gc_step_offline_nades(w, dt); gc_step_aim_botz(w, dt); }
    if (w->bomb_state == BOMB_PLANTED && (beep_cd -= dt) <= 0.0f) {
        audio_play(SFX_BEEP, 0.65f);
        beep_cd = w->bomb_timer < 5.0f ? 0.16f : (w->bomb_timer < 15.0f ? 0.40f : 0.90f);
    }
    fx_step(w, dt);
    if (w->online) rinterp_apply(w, client_time);
}
