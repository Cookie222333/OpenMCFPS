// Articulated Minecraft player model (Mo' Bends / Fresh Animations style segmented elbows & knees + 64x64 UV).
#ifndef MC_MODEL_H
#define MC_MODEL_H

#include "raylib.h"
#include "mc_skin.h"

typedef struct {
    float walk_phase;
    float speed01;
    float aim_pitch;
    float idle_t;
    float reload_t;    // 0..1 third-person visible reload motion!
    float strafe_lean; // -1..+1 Mo' Bends lateral torso roll on strafe
    float land_squish; // 0..1 Mo' Bends landing knee compression
    int   crouched;
    int   airborne;    // 1 = mid-air jump tuck pose
    int   weapon_id;
    int   team;        // -1 menu preview, TEAM_T red badge, TEAM_CT blue badge
    int   hurt;
    int   show_gun;
    int   show_cape;
    int   has_bomb;
    float head_yaw_deg; // optional mouse-tracking head yaw (main menu showcase!)
} McAnim;

void mc_draw_player(const McSkin *skin, Vector3 pos, float yaw_rad, const McAnim *a);
void mc_draw_fp_arm(const McSkin *skin, int is_left, float length_scale);

#endif
