// CS2-style Spectator System: First-Person, Third-Person Chase, Free-Roam Camera & CozyUI+ HUD.
#ifndef SPECTATOR_H
#define SPECTATOR_H

#include "game_client.h"
#include "config.h"
#include "raylib.h"

enum {
    SPEC_FIRST_PERSON = 0,
    SPEC_THIRD_PERSON = 1,
    SPEC_FREE_ROAM    = 2
};

void spectator_toggle_manual(ClientWorld *w);
void spectator_update(ClientWorld *w, float dt, float mdx, float mdy, float sens);
int  spectator_get_camera(const ClientWorld *w, float base_fov, Camera3D *out_cam, Vector3 *out_fwd, int *out_hide_pid);
void spectator_draw_hud(const ClientWorld *w, const ClientConfig *cfg);

#endif
