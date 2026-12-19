// tst: xr_play_dead, playing dead in XR the player leaves the body as its ghost (doc/design/skills.md Play dead,
//  fun/body.c xr_ghost_off), on the simulator
//  - playing dead (PlayingDead): the body goes limp (Limp) onto its back, the view never turned (xr_view_rotation)
//  - walking 3m in the room: the view goes with the player, up to xr_ghost_leash (2m, scaled) from the body, its ghost's
//    body (the realm's ghost kind, xr_ghost_body_place) there, its head on the view's neck; a look back at the body
//    (tst/xr_eyes/play_dead_ghost.bmp)
//  - stopping (the head back, PlayingDead off): the view back on the body, the ghost's body gone
//  - run: bash bsh/tst.sh xr_play_dead
int zox_tst_xr_pd_frames = 0;
float3 zox_tst_xr_pd_from;          // the eyes before
float4 zox_tst_xr_pd_view;          // the view's facing before
float zox_tst_xr_pd_turned = 1;     // the view's turn as it lay down (radians)
byte zox_tst_xr_pd_limp = 0;
float zox_tst_xr_pd_walked = -1;    // the eyes off where they were, walked 3m (metres, flat)
float zox_tst_xr_pd_back = -1;      // the eyes off where they were, back in the body
byte zox_tst_xr_pd_ghost = 0;       // its ghost's body there, walked off
float zox_tst_xr_pd_ghost_off = -1; // the ghost's head off the view's eyes (metres)
byte zox_tst_xr_pd_ghost_gone = 0;

byte zox_tst_xr_play_dead_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
        return 0;
    }
    const entity character = xr_body_character(world);
    if (!zox_valid(character) || !xr_body_head(world, xr_camera)) {
        zox_tst_waiting = "the xr camera on the character's head";
        return 0;
    }
    const int f = ++zox_tst_xr_pd_frames;
    zox_tst_waiting = "the player to play dead, walk off and come back";
    if (f == 30) {
        zox_tst_xr_pd_from = zox_tst_xr_body_eyes();
        zox_tst_xr_pd_view = xr_view_rotation;
        zox_add(character, PlayingDead);
    } else if (f == 60) {
        zox_tst_xr_pd_turned = quaternion_angle(quaternion_rotate(quaternion_inverse(zox_tst_xr_pd_view), xr_view_rotation));
        zox_tst_xr_pd_limp = zox_has(get_skeleton(world, character), Limp);
    } else if (f > 60 && f <= 160) {
        xr_sim_script_head_position = (float3) { (f - 60) * 0.03f, 0, 0 };
    } else if (f == 165) {
        xr_script_head_euler = (float3) { -0.5f, (float) M_PI * 0.5f, 0 };  // looking back down at the body
    } else if (f == 172) {
        zox_tst_xr_eyes_screenshot("play_dead_ghost");
    } else if (f == 176) {
        xr_script_head_euler = float3_zero;
        zox_tst_xr_pd_ghost = zox_valid(xr_ghost_body);
        const entity head = zox_tst_xr_pd_ghost ? zox_get_link(world, get_skeleton(world, xr_ghost_body), HeadBoneLink) : 0;
        if (zox_valid(head)) {
            zox_tst_xr_pd_ghost_off = float3_distance(zox_getv(head, Position3D), zox_tst_xr_body_eyes());
        }
    } else if (f == 180) {
        zox_tst_xr_pd_walked = zox_tst_xr_body_across(zox_tst_xr_body_eyes(), zox_tst_xr_pd_from);
        xr_sim_script_head_position = float3_zero;
        zox_remove(character, PlayingDead);
    } else if (f == 240) {
        zox_tst_xr_pd_back = zox_tst_xr_body_across(zox_tst_xr_body_eyes(), zox_tst_xr_pd_from);
        zox_tst_xr_pd_ghost_gone = !zox_valid(xr_ghost_body);
        return 1;
    }
    return 0;
}

void zox_tst_xr_play_dead_check(ecs* world) {
    const float leash = xr_ghost_leash * xr_body_scale(world, xr_body_character(world));
    zox_log("[tst] xr_play_dead: limp [%i], the view turned [%.4f], walked off [%.3f] (leash [%.3f]), back [%.3f]",
        zox_tst_xr_pd_limp, zox_tst_xr_pd_turned, zox_tst_xr_pd_walked, leash, zox_tst_xr_pd_back);
    zox_tst_check(zox_tst_xr_pd_limp, "playing dead, the body isn't limp");
    zox_tst_check(zox_tst_xr_pd_turned < 0.001f, "lying down turned the view [%f]", zox_tst_xr_pd_turned);
    zox_tst_check(zox_tst_xr_pd_walked > leash * 0.9f && zox_tst_xr_pd_walked < leash + 0.2f,
        "walking 3m off the body the view went [%f], not to the leash [%f]", zox_tst_xr_pd_walked, leash);
    zox_log("[tst] xr_play_dead: its ghost's body [%i], its head [%.3f] off the eyes, gone after [%i]",
        zox_tst_xr_pd_ghost, zox_tst_xr_pd_ghost_off, zox_tst_xr_pd_ghost_gone);
    zox_tst_check(zox_tst_xr_pd_ghost, "walked off, no ghost's body");
    zox_tst_check(zox_tst_xr_pd_ghost_off >= 0 && zox_tst_xr_pd_ghost_off < 0.3f, "the ghost's head [%f] off the eyes", zox_tst_xr_pd_ghost_off);
    zox_tst_check(zox_tst_xr_pd_ghost_gone, "up again, the ghost's body stayed");
    zox_tst_check(zox_tst_xr_pd_back >= 0 && zox_tst_xr_pd_back < 0.3f, "up again the view isn't back on the body [%f]", zox_tst_xr_pd_back);
}

void zox_tsts_xr_play_dead(ecs* world) {
    zox_tst_add("xr_play_dead", zox_tst_xr_play_dead_ready, zox_tst_xr_play_dead_check, 150);
    zox_tst_set_game("xr_play_dead");
    zox_tst_set_setup("xr_play_dead", zox_tst_xr_sim_setup, 1);
}
