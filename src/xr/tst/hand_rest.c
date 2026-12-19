// tst: xr_hand_rest, an untracked hand hangs at the body's side (fun/hands.c xr_hands_rest), not held where it was
//  - on the XR body fixture, the right hand scripted out to the side past its reach (xr_script_point_on): its arm
//    out, then the hands lost (xr_sim_script_lost, a controller asleep) and the body walks (the left stick)
//  - reaching, the hand out from its shoulder; lost and walking, the hand under its shoulder (down at least
//    zox_tst_xr_hand_rest_down of its reach) and no further from it than its reach: it held its last pose, stretched
//    across the view after where the controller was as the body walked away (a Quest play test)
//  - run: bash bsh/tst.sh xr_hand_rest
#define zox_tst_xr_hand_rest_down 0.6f
int zox_tst_xr_hand_rest_frame = 0;
float zox_tst_xr_hand_rest_out = 0;      // reaching: the hand out from its shoulder, across, of its reach
float zox_tst_xr_hand_rest_below = 0;    // lost: the hand under its shoulder, of its reach
float zox_tst_xr_hand_rest_from = 9;     // lost: the hand from its shoulder, of its reach
float zox_tst_xr_hand_rest_walked = 0;
float3 zox_tst_xr_hand_rest_start;

// the right hand from its shoulder, of the arm's reach: across (level) and down
static byte zox_tst_xr_hand_rest_measure(ecs* world, float* across, float* down, float* from) {
    const entity shoulder = xr_hands_shoulder(world, get_skeleton(world, xr_body_character(world)), xr_hand_right);
    ik_arm arm;
    if (!zox_valid(shoulder) || !ik_arm_find(world, shoulder, &arm)) {
        return 0;
    }
    const float3 s = zox_getv(shoulder, Position3D);
    const float3 el = zox_getv(arm.bones[arm.length - 2], Position3D);
    const float3 h = zox_getv(arm.bones[arm.length - 1], Position3D);
    const float reach = float3_distance(s, el) + float3_distance(el, h);
    const float3 d = float3_sub(h, s);
    *across = sqrtf(d.x * d.x + d.z * d.z) / reach;
    *down = -d.y / reach;
    *from = float3_length(d) / reach;
    return 1;
}

byte zox_tst_xr_hand_rest_ready(ecs* world) {
    if (zox_tst_xs_fixture_stage < 3) {
        zox_tst_xs_fixture_ready(world);
        return 0;
    }
    const entity character = xr_body_character(world);
    if (!zox_valid(character) || !xr_body_head(world, xr_camera)) {
        zox_tst_waiting = "the xr camera on the character's head";
        return 0;
    }
    const int f = ++zox_tst_xr_hand_rest_frame;
    zox_tst_progress(f);
    float across, down, from;
    if (f < 60) {
        zox_tst_waiting = "the right hand reaching out";
        xr_script_point_on[xr_hand_right] = 1;
        xr_script_point_place[xr_hand_right] = (float3) { 0.9f, -0.15f, -0.3f };
        xr_script_point_euler[xr_hand_right] = float3_zero;
        if (f == 59 && zox_tst_xr_hand_rest_measure(world, &across, &down, &from)) {
            zox_tst_xr_hand_rest_out = across;
        }
        return 0;
    }
    zox_tst_waiting = "the hands lost, walking";
    if (f == 60) {
        xr_script_point_on[xr_hand_right] = 0;
        xr_sim_script_lost = 1;
        zox_tst_xr_hand_rest_start = zox_getv(character, Position3D);
    }
    xr_sim_script_left_stick = (float2) { 0, 1 };
    // walked at a fixed 60 fps: its 120 frames are 2 seconds at any load
    zox_delta_time_override = 1.0 / 60.0;
    zox_delta_time_override_count = 2;
    if (f < 180) {
        return 0;
    }
    if (zox_tst_xr_hand_rest_measure(world, &across, &down, &from)) {
        zox_tst_xr_hand_rest_below = down;
        zox_tst_xr_hand_rest_from = from;
    }
    const float3 moved = float3_sub(zox_getv(character, Position3D), zox_tst_xr_hand_rest_start);
    zox_tst_xr_hand_rest_walked = sqrtf(moved.x * moved.x + moved.z * moved.z);
    xr_sim_script_left_stick = float2_zero;
    xr_sim_script_lost = 0;
    return 1;
}

void zox_tst_xr_hand_rest_check(ecs* world) {
    (void) world;
    zox_log("[tst] xr_hand_rest: reaching the hand [%.2f] out; lost it's [%.2f] down, [%.2f] from its shoulder (of its reach), walked [%.2f]",
        zox_tst_xr_hand_rest_out, zox_tst_xr_hand_rest_below, zox_tst_xr_hand_rest_from, zox_tst_xr_hand_rest_walked);
    zox_tst_check(zox_tst_xr_hand_rest_out > 0.5f, "reaching, the hand only [%.2f] out", zox_tst_xr_hand_rest_out);
    zox_tst_check(zox_tst_xr_hand_rest_walked > 1, "the body walked only [%.2f]", zox_tst_xr_hand_rest_walked);
    zox_tst_check(zox_tst_xr_hand_rest_below > zox_tst_xr_hand_rest_down, "lost, the hand only [%.2f] under its shoulder", zox_tst_xr_hand_rest_below);
    zox_tst_check(zox_tst_xr_hand_rest_from < 1.02f, "lost, the hand [%.2f] of its reach from its shoulder", zox_tst_xr_hand_rest_from);
}

void zox_tsts_xr_hand_rest(ecs* world) {
    zox_tst_add("xr_hand_rest", zox_tst_xr_hand_rest_ready, zox_tst_xr_hand_rest_check, 120);
    zox_tst_set_setup("xr_hand_rest", zox_tst_xr_stick_setup, 1);
}
