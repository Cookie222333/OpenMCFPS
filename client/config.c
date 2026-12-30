#include "config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "weapons.h"

void xh_preset(CrosshairCfg *xh, int idx)
{
    static const unsigned char COLS[6][3] = {
        { 0, 255, 200 }, { 40, 255, 60 }, { 255, 255, 40 },
        { 255, 255, 255 }, { 255, 90, 210 }, { 255, 60, 60 }
    };
    int k = ((idx % 6) + 6) % 6;
    xh->r = COLS[k][0]; xh->g = COLS[k][1]; xh->b = COLS[k][2];
}

void config_defaults(ClientConfig *c)
{
    memset(c, 0, sizeof *c);
    snprintf(c->name, sizeof c->name, "Steve");
    snprintf(c->last_host, sizeof c->last_host, "127.0.0.1");
    c->port = DEFAULT_PORT;
    c->host_map = 0;
    c->host_bots = 5;
    c->host_mode = MODE_DEFUSE;
    c->primary_weap = WEAP_AK47;
    c->secondary_weap = WEAP_GLOCK;
    c->lang = 0;
    c->sensitivity = 0.0022f;
    c->ads_sens_mult = 0.65f;
    c->fov = 80.0f;
    c->volume = 0.72f;
    c->quality = 3;
    c->shadow_strength = 1.0f;
    c->shadow_size = 1.0f;
    c->strafe_tilt_deg = 1.0f;
    c->menu_weapon = WEAP_AK47;
    c->fullscreen = 0;
    c->optic_color = 0;
    c->show_fps = 1;
    c->show_ping = 1;
    c->show_tick = 1;
    c->avatar_style = 2;
    c->xh = (CrosshairCfg){ 1, 7, 2, 3, 1, 0, 1, 0, 255, 195, 240 };
}

static void trim_nl(char *s)
{
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r' || s[n - 1] == ' ')) s[--n] = '\0';
}

void config_load(ClientConfig *c, const char *path)
{
    config_defaults(c);
    FILE *fp = fopen(path, "r");
    if (!fp) return;
    char line[160];
    while (fgets(line, sizeof line, fp)) {
        trim_nl(line);
        if (!line[0] || line[0] == '#' || line[0] == '[') continue;
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        const char *k = line, *v = eq + 1;
        if (!strcmp(k, "name")) snprintf(c->name, sizeof c->name, "%s", v);
        else if (!strcmp(k, "last_host")) snprintf(c->last_host, sizeof c->last_host, "%s", v);
        else if (!strcmp(k, "port")) c->port = atoi(v);
        else if (!strcmp(k, "host_map")) c->host_map = atoi(v);
        else if (!strcmp(k, "host_bots")) c->host_bots = atoi(v);
        else if (!strcmp(k, "host_mode")) c->host_mode = atoi(v);
        else if (!strcmp(k, "primary_weap")) c->primary_weap = atoi(v);
        else if (!strcmp(k, "secondary_weap")) c->secondary_weap = atoi(v);
        else if (!strcmp(k, "lang")) c->lang = atoi(v);
        else if (!strcmp(k, "sensitivity")) c->sensitivity = (float)atof(v);
        else if (!strcmp(k, "ads_sens_mult")) c->ads_sens_mult = (float)atof(v);
        else if (!strcmp(k, "fov")) c->fov = (float)atof(v);
        else if (!strcmp(k, "volume")) c->volume = (float)atof(v);
        else if (!strcmp(k, "quality")) c->quality = atoi(v);
        else if (!strcmp(k, "shadow_strength")) c->shadow_strength = (float)atof(v);
        else if (!strcmp(k, "shadow_size")) c->shadow_size = (float)atof(v);
        else if (!strcmp(k, "strafe_tilt_deg")) c->strafe_tilt_deg = (float)atof(v);
        else if (!strcmp(k, "menu_weapon")) c->menu_weapon = atoi(v);
        else if (!strcmp(k, "fullscreen")) c->fullscreen = atoi(v) != 0;
        else if (!strcmp(k, "optic_color")) c->optic_color = atoi(v);
        else if (!strcmp(k, "sky_style")) c->sky_style = atoi(v);
        else if (!strcmp(k, "show_fps")) c->show_fps = atoi(v) != 0;
        else if (!strcmp(k, "show_ping")) c->show_ping = atoi(v) != 0;
        else if (!strcmp(k, "show_tick")) c->show_tick = atoi(v) != 0;
        else if (!strcmp(k, "avatar_style")) c->avatar_style = atoi(v);
        else if (!strcmp(k, "avatar_path")) snprintf(c->avatar_path, sizeof c->avatar_path, "%s", v);
        else if (!strcmp(k, "sim_lag_ms")) c->sim_lag_ms = atoi(v);
        else if (!strcmp(k, "sim_loss_pct")) c->sim_loss_pct = atoi(v);
        else if (!strcmp(k, "xh_style")) c->xh.style = atoi(v);
        else if (!strcmp(k, "xh_len")) c->xh.len = atoi(v);
        else if (!strcmp(k, "xh_thick")) c->xh.thick = atoi(v);
        else if (!strcmp(k, "xh_gap")) c->xh.gap = atoi(v);
        else if (!strcmp(k, "xh_outline")) c->xh.outline = atoi(v);
        else if (!strcmp(k, "xh_tshape")) c->xh.tshape = atoi(v) != 0;
        else if (!strcmp(k, "xh_dot")) c->xh.dot = atoi(v) != 0;
        else if (!strcmp(k, "xh_r")) c->xh.r = atoi(v);
        else if (!strcmp(k, "xh_g")) c->xh.g = atoi(v);
        else if (!strcmp(k, "xh_b")) c->xh.b = atoi(v);
        else if (!strcmp(k, "xh_a")) c->xh.a = atoi(v);
    }
    fclose(fp);
    if (c->port <= 0 || c->port > 65535) c->port = DEFAULT_PORT;
    if (!weapon_is_primary(c->primary_weap)) c->primary_weap = WEAP_AK47;
    if (!weapon_is_secondary(c->secondary_weap)) c->secondary_weap = WEAP_GLOCK;
    if (c->sensitivity < 0.0004f) c->sensitivity = 0.0004f;
    if (c->sensitivity > 0.02f) c->sensitivity = 0.02f;
    if (c->ads_sens_mult < 0.25f) c->ads_sens_mult = 0.25f;
    if (c->ads_sens_mult > 1.0f) c->ads_sens_mult = 1.0f;
    if (c->fov < 60.0f) c->fov = 60.0f; if (c->fov > 110.0f) c->fov = 110.0f;
    if (c->volume < 0.0f) c->volume = 0.0f; if (c->volume > 1.0f) c->volume = 1.0f;
    if (c->quality < 0 || c->quality > 4) c->quality = 3;
    if (c->shadow_strength < 0.0f) c->shadow_strength = 0.0f; if (c->shadow_strength > 1.5f) c->shadow_strength = 1.5f;
    if (c->shadow_size < 0.5f) c->shadow_size = 0.5f; if (c->shadow_size > 2.0f) c->shadow_size = 2.0f;
    if (c->strafe_tilt_deg < 0.0f) c->strafe_tilt_deg = 0.0f;
    if (c->strafe_tilt_deg > 5.0f) c->strafe_tilt_deg = 5.0f;
    if (c->menu_weapon < 0 || c->menu_weapon >= WEAP_COUNT) c->menu_weapon = WEAP_AK47;
    if (c->optic_color < 0 || c->optic_color > 3) c->optic_color = 0;
    if (c->sky_style < 0 || c->sky_style > 5) c->sky_style = 0;
    if (c->avatar_style < 0 || c->avatar_style > 3) c->avatar_style = 0;
    if (c->host_bots < 0 || c->host_bots > 9) c->host_bots = 5;
    if (c->xh.style < 0 || c->xh.style > 3) c->xh.style = 1;
    if (c->xh.len < 0) c->xh.len = 0; if (c->xh.len > 20) c->xh.len = 20;
    if (c->xh.thick < 1) c->xh.thick = 1; if (c->xh.thick > 6) c->xh.thick = 6;
    if (c->xh.gap < -4) c->xh.gap = -4; if (c->xh.gap > 16) c->xh.gap = 16;
    if (c->xh.outline < 0) c->xh.outline = 0; if (c->xh.outline > 3) c->xh.outline = 3;
    if (c->xh.a < 50) c->xh.a = 50; if (c->xh.a > 255) c->xh.a = 255;
}

void config_save(const ClientConfig *c, const char *path)
{
    FILE *fp = fopen(path, "w");
    if (!fp) return;
    fprintf(fp, "[OpenMCFPS]\nname=%s\nlast_host=%s\nport=%d\nhost_map=%d\nhost_bots=%d\n"
                "host_mode=%d\nprimary_weap=%d\nsecondary_weap=%d\nlang=%d\n"
                "sensitivity=%.5f\nads_sens_mult=%.2f\nfov=%.1f\nvolume=%.2f\nquality=%d\nshadow_strength=%.2f\nshadow_size=%.2f\nstrafe_tilt_deg=%.1f\nmenu_weapon=%d\n"
                "fullscreen=%d\noptic_color=%d\nsky_style=%d\nshow_fps=%d\nshow_ping=%d\nshow_tick=%d\n"
                "avatar_style=%d\navatar_path=%s\nsim_lag_ms=%d\nsim_loss_pct=%d\n"
                "xh_style=%d\nxh_len=%d\nxh_thick=%d\nxh_gap=%d\nxh_outline=%d\n"
                "xh_tshape=%d\nxh_dot=%d\nxh_r=%d\nxh_g=%d\nxh_b=%d\nxh_a=%d\n",
            c->name, c->last_host, c->port, c->host_map, c->host_bots,
            c->host_mode, c->primary_weap, c->secondary_weap, c->lang,
            c->sensitivity, c->ads_sens_mult, c->fov, c->volume, c->quality, c->shadow_strength, c->shadow_size, c->strafe_tilt_deg, c->menu_weapon,
            c->fullscreen ? 1 : 0, c->optic_color, c->sky_style, c->show_fps ? 1 : 0, c->show_ping ? 1 : 0, c->show_tick ? 1 : 0,
            c->avatar_style, c->avatar_path, c->sim_lag_ms, c->sim_loss_pct,
            c->xh.style, c->xh.len, c->xh.thick, c->xh.gap, c->xh.outline,
            c->xh.tshape, c->xh.dot, c->xh.r, c->xh.g, c->xh.b, c->xh.a);
    fclose(fp);
}
