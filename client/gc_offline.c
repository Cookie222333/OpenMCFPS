#include "gc_offline.h"

#include <math.h>
#include <stdio.h>
#include "audio.h"
#include "fx.h"
#include "net_client.h"
#include "raycast.h"
#include "weapons.h"

static int   shot_counter = 0;
static float recoil_decay_t = 0.0f;
static const char *BOTZ_NAMES[8] = {
    "Notch", "Alex", "Steve", "jeb_", "Etho", "Mumbo", "Grumm", "Herobrine"
};

static void place_botz(ClientWorld *w, int idx)
{
    static const float DIST[3] = { 13.5f, 20.5f, 27.5f };
    float r = DIST[w->botz_dist_idx % 3];
    float ang = (float)idx * (6.2831853f / 8.0f);
    float cx = w->map.w * MAP_CELL_SIZE * 0.5f, cz = w->map.h * MAP_CELL_SIZE * 0.5f;
    float bx = cx + sinf(ang) * r, bz = cz + cosf(ang) * r;
    ViewPlayer *p = &w->players[idx + 1];
    p->active = 1; p->alive = 1; p->is_bot = 1; p->team = TEAM_CT; p->hp = 100;
    p->weapon = WEAP_AK47; p->on_ground = 1; p->hurt = 0; p->bot_respawn = 0.0f;
    p->x = p->bot_anchor_x = bx; p->z = p->bot_anchor_z = bz;
    p->y = map_low_h(&w->map, (int)floorf(bx / MAP_CELL_SIZE), (int)floorf(bz / MAP_CELL_SIZE));
    p->prev_y = p->y; p->yaw = atan2f(cx - bx, cz - bz);
    p->bot_dir = (idx & 1) ? 1.0f : -1.0f;
    snprintf(p->name, NAME_LEN, "%s", BOTZ_NAMES[idx % 8]);
}

void gc_spawn_aim_botz(ClientWorld *w)
{
    for (int i = 0; i < 8; i++) place_botz(w, i);
}

void gc_step_aim_botz(ClientWorld *w, float dt)
{
    if (w->map.index != 1) return;
    float cx = w->map.w * MAP_CELL_SIZE * 0.5f, cz = w->map.h * MAP_CELL_SIZE * 0.5f;
    for (int i = 0; i < 8; i++) {
        ViewPlayer *p = &w->players[i + 1];
        if (!p->active) { place_botz(w, i); continue; }
        if (p->hurt > 0) p->hurt--;
        if (!p->alive) {
            if ((p->bot_respawn -= dt) <= 0.0f) place_botz(w, i);
            continue;
        }
        p->yaw = atan2f(cx - p->x, cz - p->z);
        if (w->botz_move) {
            float tx = -cosf(p->yaw), tz = sinf(p->yaw);
            float spd = 3.8f;
            p->x += tx * p->bot_dir * spd * dt; p->z += tz * p->bot_dir * spd * dt;
            float dx = p->x - p->bot_anchor_x, dz = p->z - p->bot_anchor_z;
            if (dx * dx + dz * dz > 18.0f) p->bot_dir = -p->bot_dir;
            p->speed01 = 0.72f;
            p->strafe_lean += (p->bot_dir * 0.65f - p->strafe_lean) * (1.0f - expf(-9.0f * dt));
        } else {
            p->speed01 = 0.0f; p->strafe_lean *= expf(-9.0f * dt);
        }
    }
}

void gc_buy_item(ClientWorld *w, uint8_t item)
{
    if (w->online) { net_send_buy_item(item); return; }
    if (item == BUY_KEVLAR) { w->armor = 100; return; }
    if (item == BUY_HELMET) { w->armor = 100; w->helmet = 1; return; }
    if (item >= BUY_HE && item <= BUY_MOLOTOV) { w->nades_inv[item - BUY_HE] = (item == BUY_FLASH ? 2 : 1); return; }
    if (weapon_is_primary(item)) {
        w->last_weapon = (w->local.weapon != item) ? w->local.weapon : WEAP_KNIFE;
        w->local.primary_weap = item; w->local.weapon = item;
        const WeaponDef *wd = weapon_def(item);
        w->local.ammo[item] = wd->mag_size; w->local.reserve[item] = wd->max_reserve;
        w->equip_t = 1.0f; w->scope_stage = 0; w->reloading = 0; w->reload_t = 0.0f;
    } else if (weapon_is_secondary(item)) {
        w->last_weapon = (w->local.weapon != item) ? w->local.weapon : WEAP_KNIFE;
        w->local.secondary_weap = item; w->local.weapon = item;
        const WeaponDef *wd = weapon_def(item);
        w->local.ammo[item] = wd->mag_size; w->local.reserve[item] = wd->max_reserve;
        w->equip_t = 1.0f; w->scope_stage = 0; w->reloading = 0; w->reload_t = 0.0f;
    }
}

void gc_throw_nade(ClientWorld *w, uint8_t nade_type)
{
    if (!w->local.alive || nade_type > NADE_MOLOTOV) return;
    if (w->online) {
        if (w->game_mode == MODE_DEFUSE && w->nades_inv[nade_type] == 0) return;
        net_send_throw_nade(nade_type, w->cam_yaw, w->cam_pitch);
        audio_play_weapon(WEAP_KNIFE, 0.50f); return;
    }
    int slot = -1;
    for (int i = 0; i < MAX_NADES; i++) if (!w->nades[i].active) { slot = i; break; }
    if (slot < 0) return;
    float cp = cosf(w->cam_pitch);
    float fx = sinf(w->cam_yaw) * cp, fy = sinf(w->cam_pitch), fz = cosf(w->cam_yaw) * cp;
    w->nades[slot] = (ViewNade){
        1, nade_type, NSTATE_FLY,
        w->cam_x + fx * 0.45f, w->cam_y - 0.12f, w->cam_z + fz * 0.45f,
        fx * 16.5f + w->local.vx * 0.35f, fy * 16.5f + 3.4f, fz * 16.5f + w->local.vz * 0.35f,
        nade_type == NADE_FLASH ? 1.35f : (nade_type == NADE_MOLOTOV ? 2.1f : 1.60f)
    };
    if (w->nade_count < MAX_NADES) w->nade_count = MAX_NADES;
    audio_play_weapon(WEAP_KNIFE, 0.50f);
}

void gc_step_offline_nades(ClientWorld *w, float dt)
{
    if (w->flash_blind > 0.0f && (w->flash_blind -= dt * 0.45f) < 0.0f) w->flash_blind = 0.0f;
    for (int i = 0; i < MAX_NADES; i++) {
        ViewNade *n = &w->nades[i]; if (!n->active) continue;
        n->timer -= dt;
        if (n->state == NSTATE_SMOKE || n->state == NSTATE_FIRE) { if (n->timer <= 0.0f) n->active = 0; continue; }
        n->vy -= 18.0f * dt;
        float nx = n->x + n->vx * dt;
        int hx = w->map.vcol ? vcol_aabb_solid(w->map.vcol, nx - 0.12f, n->y, n->z - 0.12f, nx + 0.12f, n->y + 0.24f, n->z + 0.12f)
                             : (map_low_h(&w->map, (int)floorf(nx / MAP_CELL_SIZE), (int)floorf(n->z / MAP_CELL_SIZE)) > n->y + 0.1f);
        if (hx) n->vx *= -0.48f; else n->x = nx;
        float nz = n->z + n->vz * dt;
        int hz = w->map.vcol ? vcol_aabb_solid(w->map.vcol, n->x - 0.12f, n->y, nz - 0.12f, n->x + 0.12f, n->y + 0.24f, nz + 0.12f)
                             : (map_low_h(&w->map, (int)floorf(n->x / MAP_CELL_SIZE), (int)floorf(nz / MAP_CELL_SIZE)) > n->y + 0.1f);
        if (hz) n->vz *= -0.48f; else n->z = nz;
        float ny = n->y + n->vy * dt;
        if (w->map.vcol) {
            if (vcol_aabb_solid(w->map.vcol, n->x - 0.12f, ny, n->z - 0.12f, n->x + 0.12f, ny + 0.24f, n->z + 0.12f)) {
                if (n->vy < 0.0f && n->type == NADE_MOLOTOV) { audio_play(SFX_MOLOTOV, 0.85f); n->state = NSTATE_FIRE; n->vx = n->vy = n->vz = 0.0f; n->timer = 7.0f; continue; }
                n->vy *= -0.42f; n->vx *= 0.68f; n->vz *= 0.68f;
            } else n->y = ny;
        } else {
            n->y = ny;
            float fl = map_low_h(&w->map, (int)floorf(n->x / MAP_CELL_SIZE), (int)floorf(n->z / MAP_CELL_SIZE));
            if (n->y < fl + 0.12f) {
                n->y = fl + 0.12f;
                if (n->type == NADE_MOLOTOV) { audio_play(SFX_MOLOTOV, 0.85f); n->state = NSTATE_FIRE; n->vx = n->vy = n->vz = 0.0f; n->timer = 7.0f; continue; }
                n->vy *= -0.42f; n->vx *= 0.68f; n->vz *= 0.68f;
            }
        }
        if (n->timer <= 0.0f) {
            if (n->type == NADE_HE) { audio_play(SFX_EXPLODE, 0.95f); fx_spawn_burst(w, n->x, n->y + 0.3f, n->z, 18, 255, 165, 65, 0.12f); n->active = 0; }
            else if (n->type == NADE_FLASH) { audio_play(SFX_EXPLODE, 0.50f); w->flash_blind = 0.85f; n->active = 0; }
            else if (n->type == NADE_MOLOTOV) { audio_play(SFX_MOLOTOV, 0.85f); n->state = NSTATE_FIRE; n->vx = n->vy = n->vz = 0.0f; n->timer = 7.0f; }
            else { n->state = NSTATE_SMOKE; n->vx = n->vy = n->vz = 0.0f; n->timer = 15.0f; }
        }
    }
}

void gc_trigger_gun_shake(ClientWorld *w, int weap)
{
    float pk, yk;
    weapon_recoil(weap, shot_counter++, &pk, &yk);
    w->cam_pitch += pk * 0.68f; w->cam_yaw += yk * 0.72f;
    if (w->cam_pitch > 1.48f) w->cam_pitch = 1.48f;
    w->muzzle_t = 0.055f; w->recoil = 1.0f;
    w->recoil_y += pk * 24.0f; if (w->recoil_y > 1.8f) w->recoil_y = 1.8f;
    w->recoil_x += yk * 36.0f + ((shot_counter & 1) ? 0.14f : -0.14f);
    if (w->recoil_x > 1.2f) w->recoil_x = 1.2f; if (w->recoil_x < -1.2f) w->recoil_x = -1.2f;
    recoil_decay_t = 0.34f;
    fx_spawn_shell(w, w->cam_x, w->cam_y, w->cam_z, w->cam_yaw);
}

void gc_step_offline_weapon(ClientWorld *w, const InputCmd *cmd)
{
    if (recoil_decay_t > 0.0f && (recoil_decay_t -= cmd->dt) <= 0.0f) shot_counter = 0;
    PlayerSim *ps = &w->local;
    if (ps->fire_cd > 0.0f) ps->fire_cd -= cmd->dt;
    if (ps->reload_cd > 0.0f && (ps->reload_cd -= cmd->dt) <= 0.0f) {
        ps->reload_cd = 0.0f; ps->ammo[ps->weapon] = weapon_def(ps->weapon)->mag_size;
    }
    const WeaponDef *wd = weapon_def(ps->weapon);
    if ((cmd->buttons & BTN_RELOAD) && wd->mode != FMODE_MELEE && wd->mode != FMODE_BOMB &&
        ps->reload_cd <= 0.0f && ps->ammo[ps->weapon] < wd->mag_size) {
        ps->reload_cd = wd->reload_time; w->scope_stage = 0; audio_play(SFX_RELOAD, 0.72f);
    }
    w->reloading = ps->reload_cd > 0.0f;
    if (wd->mode == FMODE_BOMB) return;

    int fire = (cmd->buttons & BTN_FIRE) != 0;
    int alt = (wd->mode == FMODE_MELEE && (cmd->buttons & BTN_ALTFIRE) != 0);
    int go = (ps->burst_left > 0) || alt || (fire && (wd->mode == FMODE_AUTO || !ps->prev_fire));
    ps->prev_fire = (uint8_t)fire;
    if (!go || ps->fire_cd > 0.0f || ps->reload_cd > 0.0f) return;
    if (wd->mode == FMODE_MELEE) {
        ps->fire_cd = alt ? 0.48f : wd->fire_interval;
        if (w->swing_t <= 0.1f) { w->inspect_t = w->equip_t = 0.0f; w->swing_t = 1.0f; w->swing_heavy = alt; audio_play_weapon(WEAP_KNIFE, 0.72f); }
        return;
    }
    if (ps->ammo[ps->weapon] == 0) { audio_play(SFX_EMPTY, 0.55f); ps->reload_cd = wd->reload_time; w->scope_stage = 0; audio_play(SFX_RELOAD, 0.62f); return; }

    ps->ammo[ps->weapon]--; ps->fire_cd = wd->fire_interval;
    if (ps->burst_left > 0) { if (!--ps->burst_left) ps->fire_cd = 0.32f; }
    else if (wd->mode == FMODE_BURST && ps->ammo[ps->weapon] > 0) ps->burst_left = 2;
    gc_trigger_gun_shake(w, ps->weapon);
    if (wd->bolt_time > 0.0f) { w->bolt_t = 1.0f; audio_play(SFX_BOLT, 0.55f); }
    if (wd->optic == OPTIC_SNIPER) w->scope_stage = 0;
    audio_play_weapon(ps->weapon, 0.78f);

    float ox = ps->x, oy = ps->y + sim_eye_h(ps), oz = ps->z;
    float sp = weapon_spread_now(ps->weapon, sqrtf(ps->vx*ps->vx + ps->vz*ps->vz), ps->on_ground, ps->crouched, w->scope_stage > 0);
    for (int p = 0; p < wd->pellets; p++) {
        float dx, dy, dz;
        weapon_ray_dir(w->cam_yaw, w->cam_pitch, sp, cmd->seq, p, &dx, &dy, &dz);
        float best_t = raycast_map(&w->map, ox, oy, oz, dx, dy, dz, wd->range);
        int hit_i = -1, hit_z = HIT_NONE;
        for (int j = 1; j < MAX_PLAYERS; j++) {
            ViewPlayer *vp = &w->players[j]; if (!vp->active || !vp->alive) continue;
            int hz = HIT_NONE;
            float pt = raycast_player(ox, oy, oz, dx, dy, dz, vp->x, vp->y, vp->z, 0, best_t, &hz);
            if (pt >= 0.0f && pt < best_t) { best_t = pt; hit_i = j; hit_z = hz; }
        }
        float hx = ox + dx * best_t, hy = oy + dy * best_t, hz_p = oz + dz * best_t;
        if (hit_i >= 1) {
            ViewPlayer *vp = &w->players[hit_i];
            int dmg = weapon_damage_zone(ps->weapon, best_t, hit_z);
            if (w->botz_armor && (hit_z == HIT_HEAD || hit_z == HIT_CHEST || hit_z == HIT_STOMACH)) dmg = (int)(dmg * 0.78f);
            vp->hurt = 6; w->hit_t = 0.20f; w->hit_hs = (hit_z == HIT_HEAD);
            fx_spawn_burst(w, hx, hy, hz_p, 6, w->hit_hs ? 255 : 235, w->hit_hs ? 210 : 60, 50, 0.045f);
            audio_play(w->hit_hs ? SFX_HEADSHOT : SFX_HIT, 0.85f);
            if (dmg >= vp->hp) {
                vp->hp = 0; vp->alive = 0; vp->bot_respawn = 0.55f; w->botz_kills++;
                if (w->hit_hs) w->botz_hs++;
                audio_play(SFX_KILL, 0.85f);
            } else vp->hp = (uint8_t)(vp->hp - dmg);
        } else { fx_push_decal(w, hx, hy, hz_p); fx_spawn_burst(w, hx, hy, hz_p, 3, 215, 195, 160, 0.032f); }
    }
}
