// manual test: xr_fall, a headset's player shoved off its feet: only its body goes over (bones/sys/balance.c), on the
//  simulator at a fixed step
//  - the body falls, lies limp and gets up; the view never turns, tips or sinks (xr_view_rotation, fun/body.c), its eyes
//    never jump; no ghost for a fall
//  - xr_eyes/fall_down.bmp looking down at it as it lies
//  - run: bash bsh/tst.sh xr_fall
#define zox_tst_xr_fall_shove 14.0f     // metres a second
static int zox_tst_xr_fall_frames = 0, zox_tst_xr_fall_up_frame = -1, zox_tst_xr_fall_shot = 0;
static float4 zox_tst_xr_fall_view;
static float3 zox_tst_xr_fall_eyes, zox_tst_xr_fall_last;
static float zox_tst_xr_fall_turned = 0, zox_tst_xr_fall_sunk = 0, zox_tst_xr_fall_moved = 0, zox_tst_xr_fall_jumped = 0;
static byte zox_tst_xr_fall_most = 0, zox_tst_xr_fall_limp = 0, zox_tst_xr_fall_ghost = 0, zox_tst_xr_fall_locked = 1;

byte zox_tst_xr_fall_ready(ecs* world) {
    zox_tst_step(1.0 / 60);
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
        return 0;
    }
    const entity character = xr_body_character(world);
    const entity skeleton = zox_valid(character) ? get_skeleton(world, character) : 0;
    if (!zox_valid(skeleton) || !xr_body_head(world, xr_camera) || !zox_has(skeleton, SimulationNear)) {
        zox_tst_waiting = "the xr camera on the character's head, its parts bodies";
        return 0;
    }
    zox_tst_waiting = "the player to fall and get up";
    const int f = ++zox_tst_xr_fall_frames;
    if (f < 90) {
        return 0;
    }
    const float3 eyes = zox_tst_xr_body_eyes();
    if (f == 90) {
        zox_tst_xr_fall_view = xr_view_rotation;
        zox_tst_xr_fall_eyes = zox_tst_xr_fall_last = eyes;
        physics3_kick(world, character, float3_scale(xr_body_heading, zox_tst_xr_fall_shove));
        return 0;
    }
    const byte state = zox_get(skeleton, Balance)->value.state;
    zox_tst_xr_fall_most = state > zox_tst_xr_fall_most ? state : zox_tst_xr_fall_most;
    zox_tst_xr_fall_limp |= state == balance_down && zox_has(skeleton, Limp);
    zox_tst_xr_fall_ghost |= zox_valid(xr_ghost_body);
    zox_tst_xr_fall_turned = fmaxf(zox_tst_xr_fall_turned, quaternion_angle(quaternion_rotate(quaternion_inverse(zox_tst_xr_fall_view), xr_view_rotation)));
    if (state == balance_down && !zox_tst_xr_fall_shot) {
        zox_tst_xr_fall_shot = f;
        xr_script_head_euler = (float3) { -0.9f, 0, 0 };
    } else if (zox_tst_xr_fall_shot && f == zox_tst_xr_fall_shot + 15) {
        zox_tst_xr_eyes_screenshot("fall_down");
    } else if (zox_tst_xr_fall_shot && f == zox_tst_xr_fall_shot + 25) {
        xr_script_head_euler = float3_zero;
    }
    // (its own look down swings the eyes about its neck)
    if (!zox_tst_xr_fall_shot || f > zox_tst_xr_fall_shot + 30) {
        zox_tst_xr_fall_sunk = fmaxf(zox_tst_xr_fall_sunk, fabsf(eyes.y - zox_tst_xr_fall_eyes.y));
        zox_tst_xr_fall_moved = fmaxf(zox_tst_xr_fall_moved, zox_tst_xr_body_across(eyes, zox_tst_xr_fall_eyes));
        if (f != zox_tst_xr_fall_shot + 31) {
            zox_tst_xr_fall_jumped = fmaxf(zox_tst_xr_fall_jumped, float3_distance(eyes, zox_tst_xr_fall_last));
        }
    }
    zox_tst_xr_fall_last = eyes;
    if (zox_tst_xr_fall_most >= balance_falling && state == balance_steady && zox_tst_xr_fall_up_frame < 0) {
        zox_tst_xr_fall_up_frame = f - 90;
    }
    if (f < 420) {
        return 0;
    }
    zox_tst_xr_fall_locked = zox_has(character, DisableMovement);
    return 1;
}

void zox_tst_xr_fall_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] xr_fall: up again in [%.2f] seconds, the view turned [%.4f], its eyes [%.3f] up or down, [%.3f] across, at most [%.3f] in a frame",
        zox_tst_xr_fall_up_frame / 60.0f, zox_tst_xr_fall_turned, zox_tst_xr_fall_sunk, zox_tst_xr_fall_moved, zox_tst_xr_fall_jumped);
    zox_tst_check(zox_tst_xr_fall_most >= balance_down && zox_tst_xr_fall_limp, "shoved its body didn't fall and lie limp, its worst state [%i]", zox_tst_xr_fall_most);
    zox_tst_check(zox_tst_xr_fall_up_frame > 0 && !zox_tst_xr_fall_locked, "it isn't up with its movement back");
    zox_tst_check(zox_tst_xr_fall_turned < 0.001f, "its fall turned the view [%.4f]", zox_tst_xr_fall_turned);
    zox_tst_check(zox_tst_xr_fall_sunk < 0.05f, "its fall took the eyes [%.3f] up or down", zox_tst_xr_fall_sunk);
    zox_tst_check(zox_tst_xr_fall_jumped < 0.05f, "the eyes jumped [%.3f] in a frame", zox_tst_xr_fall_jumped);
    zox_tst_check(!zox_tst_xr_fall_ghost, "knocked over it left a ghost");
}

void zox_tsts_xr_fall(ecs* world) {
    (void) world;
    zox_tst_add("xr_fall", zox_tst_xr_fall_ready, zox_tst_xr_fall_check, 150);
    zox_tst_set_manual("xr_fall");
    zox_tst_set_game("xr_fall");
    zox_tst_set_setup("xr_fall", zox_tst_xr_sim_setup, 1);
}
