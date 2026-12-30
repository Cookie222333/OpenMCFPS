#include "fx.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include "weapons.h"

static uint32_t fx_rng = 0x1337u;
static int      decal_cursor = 0;

static float frng(void)
{
    fx_rng = fx_rng * 1664525u + 1013904223u;
    return ((float)(fx_rng >> 16) / 32767.5f) - 1.0f;
}

void fx_push_decal(ClientWorld *w, float hx, float hy, float hz)
{
    int slot = decal_cursor % MAX_DECALS;
    decal_cursor++;
    w->decals[slot] = (BulletDecal){ hx, hy, hz, 14.0f, 0.085f };
}

void fx_spawn_burst(ClientWorld *w, float x, float y, float z, int count,
                    uint8_t r, uint8_t g, uint8_t b, float sz)
{
    for (int k = 0; k < count; k++) {
        int slot = k % MAX_PARTICLES;
        for (int i = 0; i < MAX_PARTICLES; i++) if (w->parts[i].ttl <= 0.0f) { slot = i; break; }
        w->parts[slot] = (FxParticle){
            x, y, z, frng() * 3.8f, 1.4f + fabsf(frng()) * 3.4f, frng() * 3.8f,
            0.42f + fabsf(frng()) * 0.35f, sz, r, g, b
        };
    }
}

void fx_spawn_shell(ClientWorld *w, float x, float y, float z, float yaw)
{
    int slot = 0;
    for (int i = 0; i < MAX_PARTICLES; i++) if (w->parts[i].ttl <= 0.0f) { slot = i; break; }
    // Eject brass shell casing out to the right & slightly upward
    float rx = -cosf(yaw), rz = sinf(yaw);
    float fx = sinf(yaw), fz = cosf(yaw);
    w->parts[slot] = (FxParticle){
        x + rx * 0.24f + fx * 0.28f, y - 0.10f, z + rz * 0.24f + fz * 0.28f,
        rx * (1.8f + fabsf(frng()) * 0.8f) + frng() * 0.3f,
        1.5f + fabsf(frng()) * 0.6f,
        rz * (1.8f + fabsf(frng()) * 0.8f) + frng() * 0.3f,
        0.55f, 0.032f, 232, 192, 74
    };
}

void fx_push_feed(ClientWorld *w, const char *txt)
{
    if (w->feed_count == MAX_KILLFEED) {
        memmove(&w->feed[0], &w->feed[1], sizeof(KillFeedItem) * (MAX_KILLFEED - 1));
        w->feed_count--;
    }
    snprintf(w->feed[w->feed_count].text, sizeof w->feed[0].text, "%s", txt);
    w->feed[w->feed_count++].ttl = 6.0f;
}

void fx_step(ClientWorld *w, float dt)
{
    float hspd = sqrtf(w->local.vx * w->local.vx + w->local.vz * w->local.vz);
    if (w->local.on_ground && hspd > 0.45f) w->walk_bob += dt * (9.2f + hspd * 0.65f);
    // Smooth expressive camera & weapon lateral strafe roll + landing dip!
    float rx = -cosf(w->cam_yaw), rz = sinf(w->cam_yaw);
    float lat = (w->local.vx * rx + w->local.vz * rz) / 6.8f;
    if (lat > 1.0f) lat = 1.0f; if (lat < -1.0f) lat = -1.0f;
    w->strafe_roll += (lat - w->strafe_roll) * (1.0f - expf(-11.0f * dt));
    w->land_drop *= expf(-10.5f * dt);
    if (w->land_drop < 0.004f) w->land_drop = 0.0f;

    // Smooth ADS transition (135 ms snappiness)
    float want_ads = (w->scope_stage > 0 && !w->reloading && w->local.alive) ? 1.0f : 0.0f;
    float ads_rate = 8.5f * dt;
    if (w->ads_blend < want_ads) { w->ads_blend += ads_rate; if (w->ads_blend > want_ads) w->ads_blend = want_ads; }
    else if (w->ads_blend > want_ads) { w->ads_blend -= ads_rate; if (w->ads_blend < want_ads) w->ads_blend = want_ads; }

    // Gun-only kick decay + sway decay
    float rdec = expf(-11.5f * dt);
    w->recoil *= rdec;
    w->recoil_x *= expf(-14.0f * dt);
    w->recoil_y *= expf(-12.0f * dt);
    if (w->recoil < 0.002f) w->recoil = 0.0f;
    w->sway_x *= expf(-10.0f * dt);
    w->sway_y *= expf(-10.0f * dt);

    // Incoming hit screen-flinch decay
    if (w->flinch_t > 0.0f && (w->flinch_t -= dt) < 0.0f) w->flinch_t = 0.0f;

    const WeaponDef *wd = weapon_def(w->local.weapon);
    if (w->reloading && wd->reload_time > 0.05f) {
        w->reload_t += dt / wd->reload_time;
        if (w->reload_t > 1.0f) w->reload_t = 1.0f;
    } else {
        w->reload_t = 0.0f;
    }
    if (w->bolt_t > 0.0f && (w->bolt_t -= dt * 1.45f) < 0.0f) w->bolt_t = 0.0f;
    float eq_spd = (w->local.weapon == WEAP_KNIFE) ? 1.00f : 3.10f; // Knife draw spins 3 full turns in exactly 1.0s!
    if (w->equip_t > 0.0f && (w->equip_t -= dt * eq_spd) < 0.0f) w->equip_t = 0.0f;
    if (w->swing_t > 0.0f && (w->swing_t -= dt * 4.4f) < 0.0f) w->swing_t = 0.0f;
    float insp_spd = (w->local.weapon == WEAP_KNIFE) ? 0.52f : 0.42f;
    if (w->inspect_t > 0.0f && (w->inspect_t -= dt * insp_spd) < 0.0f) w->inspect_t = 0.0f;
    if (w->muzzle_t > 0.0f) w->muzzle_t -= dt;
    if (w->hit_t > 0.0f) w->hit_t -= dt;
    if (w->hurt_t > 0.0f) w->hurt_t -= dt;
    if (w->banner_t > 0.0f) w->banner_t -= dt;

    float sq_dec = expf(-9.0f * dt);
    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (!w->players[i].active) continue;
        w->players[i].walk_phase += dt * 10.0f * w->players[i].speed01;
        w->players[i].land_squish *= sq_dec;
        if (w->players[i].land_squish < 0.005f) w->players[i].land_squish = 0.0f;
        if (w->players[i].reloading) {
            w->players[i].reload_anim += dt * 0.7f;
            if (w->players[i].reload_anim > 1.0f) w->players[i].reload_anim = 0.0f;
        } else w->players[i].reload_anim = 0.0f;
    }
    for (int i = 0; i < MAX_DECALS; i++) if (w->decals[i].ttl > 0.0f) w->decals[i].ttl -= dt;
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (w->parts[i].ttl <= 0.0f) continue;
        w->parts[i].ttl -= dt; w->parts[i].vy -= 9.5f * dt;
        w->parts[i].x += w->parts[i].vx * dt; w->parts[i].y += w->parts[i].vy * dt; w->parts[i].z += w->parts[i].vz * dt;
    }
    for (int i = 0; i < w->feed_count; ) {
        w->feed[i].ttl -= dt;
        if (w->feed[i].ttl <= 0.0f) {
            memmove(&w->feed[i], &w->feed[i + 1], sizeof(KillFeedItem) * (size_t)(w->feed_count - i - 1));
            w->feed_count--;
        } else i++;
    }
}
