// tst: xr_hand_point, the body's hand on a hand scripted ahead (the control pipe's `head 180 -15`, `hand right 0.05
//  -0.15 -0.3`, `aim right 0 -10`: xr_script_point, the grip and aim both)
//  - on the XR body fixture, turned round and looking down, the right hand held ahead of the eyes
//  - the body's hand (its palm's middle, the hand bone's BoneCentre) within zox_tst_xr_hand_point_near of the
//    controller (its aim, where its ray's drawn from): on a headset the ray started mid-view, the hand at its edge
//  - run: bash bsh/tst.sh xr_hand_point
#define zox_tst_xr_hand_point_near 0.01f     // 2cm
float zox_tst_xr_hand_point_miss = 99;
int zox_tst_xr_hand_point_frames = 0;

// a bone's middle (its part's, BoneCentre) in the world
static float3 zox_tst_xr_bone_middle(ecs* world, entity bone, float scale) {
    const float3 off = float3_scale(float3_sub(zox_getv(bone, BoneCentre), zox_getv(bone, BonePosition)), scale);
    return float3_add(zox_getv(bone, Position3D), float4_rotate_float3(zox_getv(bone, Rotation3D), off));
}

byte zox_tst_xr_hand_point_ready(ecs* world) {
    if (zox_tst_xs_fixture_stage < 3) {
        zox_tst_xs_fixture_ready(world);
        return 0;
    }
    const entity character = xr_body_character(world);
    if (!zox_valid(character) || !xr_body_head(world, xr_camera)) {
        zox_tst_waiting = "the xr camera on the character's head";
        return 0;
    }
    const int f = ++zox_tst_xr_hand_point_frames;
    zox_tst_progress(f);
    zox_tst_waiting = "the hand held ahead";
    xr_script_head_euler = float3_scale((float3) { -15, 180, 0 }, (float) M_PI / 180);
    xr_script_point_on[xr_hand_right] = 1;
    xr_script_point_place[xr_hand_right] = (float3) { 0.05f, -0.15f, -0.3f };
    xr_script_point_euler[xr_hand_right] = float3_scale((float3) { -10, 0, 0 }, (float) M_PI / 180);
    if (f < 90) {
        return 0;
    }
    const entity shoulder = xr_hands_shoulder(world, get_skeleton(world, character), xr_hand_right);
    const entity device = xr_controllers[xr_hand_right];
    ik_arm arm;
    if (zox_valid(shoulder) && zox_valid(device) && ik_arm_find(world, shoulder, &arm)) {
        const float scale = zox_has(character, Scale1) ? zox_getv(character, Scale1) : 1;
        const float3 hand = zox_tst_xr_bone_middle(world, arm.bones[arm.length - 1], scale);
        zox_tst_xr_hand_point_miss = float3_distance(hand, zox_getv(device, Position3D));
    }
    xr_script_point_on[xr_hand_right] = 0;
    xr_script_head_euler = float3_zero;
    return 1;
}

void zox_tst_xr_hand_point_check(ecs* world) {
    (void) world;
    zox_log("[tst] xr_hand_point: the body's hand off the controller [%.3f]", zox_tst_xr_hand_point_miss);
    zox_tst_check(zox_tst_xr_hand_point_miss < zox_tst_xr_hand_point_near, "the body's hand off the scripted hand [%.3f]",
        zox_tst_xr_hand_point_miss);
}

void zox_tsts_xr_hand_point(ecs* world) {
    zox_tst_add("xr_hand_point", zox_tst_xr_hand_point_ready, zox_tst_xr_hand_point_check, 120);
    zox_tst_set_setup("xr_hand_point", zox_tst_xr_stick_setup, 1);
}
