// tst: skeleton_reach, a held arm reaches a point with ik (bones/ik/sys/arm_ik.c), turned as its target
//  - the arm skeleton fixture (arm_skeleton.c): no game, realm, body meshes or player
//  - holds the right shoulder (IKHeld, as XR hands do) on a point ahead of and below it, within its reach
//  - its hand bone lands on the point, its elbow bends (the forearm turned)
//  - turned as the target rotation (IKTargetRotation, an XR controller's): the hand's fingers along its forward, its
//    thumb up, its palm in (the anatomical rest: palm +z, the right thumb -x), rolled about it the forearm takes half
//    the twist (a wrist turning)
//  - arm_ik_system and the hierarchy run directly until the hand is on its target (a 10 run cap)
//  - run: bash bsh/tst.sh skeleton_reach
#define zox_tst_skeleton_reach_roll 1.2f

static byte zox_tst_skeleton_reach_on(ecs* world, ik_arm* arm, float3 target, float reach) {
    const entity hand = arm->bones[arm->length - 1];
    const float4 hand_rotation = zox_getv(hand, Rotation3D);
    const float4 target_rotation = zox_getv(zox_tst_arm_shoulder, IKTargetRotation);
    return float3_distance(zox_getv(hand, Position3D), target) < reach * 0.05f &&
        float3_dot(float4_rotate_float3(hand_rotation, float3_down), float4_rotate_float3(target_rotation, float3_backward)) > 0.99f &&
        float3_dot(float4_rotate_float3(hand_rotation, (float3) { -1, 0, 0 }), float4_rotate_float3(target_rotation, float3_up)) > 0.99f;
}

byte zox_tst_skeleton_reach_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_skeleton_reach_check(ecs* world) {
    zox_tst_arm_skeleton_spawn(world, 0);
    const entity shoulder = zox_tst_arm_shoulder;
    ik_arm arm;
    zox_tst_check(ik_arm_find(world, shoulder, &arm), "the right arm has no shoulder, elbow and hand");
    if (!ik_arm_find(world, shoulder, &arm)) {
        return;
    }
    const entity hand = arm.bones[arm.length - 1];
    const entity elbow = arm.bones[arm.length - 2];
    // ahead and down, by the body's facing, at 60% of the arm's length (by the bones' lengths)
    const float3 from = zox_getv(shoulder, Position3D);
    const float reach = float3_distance(from, zox_getv(elbow, Position3D)) +
        float3_distance(zox_getv(elbow, Position3D), zox_getv(hand, Position3D));
    const float4 facing = zox_getv(zox_tst_arm_owner, Rotation3D);
    const float3 direction = float3_normalize(float4_rotate_float3(facing, (float3) { 0, -0.5f, 1 }));
    const float3 target = float3_add(from, float3_scale(direction, reach * 0.6f));
    zox_add(shoulder, IKHeld);
    // rolled about its forward, as a wrist turned: the forearm takes half the twist
    zox_setv(shoulder, IKTargetRotation, quaternion_rotate(facing, quaternion_from_axis_angle(float3_backward, zox_tst_skeleton_reach_roll)));
    zox_setv(shoulder, IKTarget, target);
    zox_setv(shoulder, IKWeight, 1);
    int runs = 0;
    while (runs < 10 && !(runs && zox_tst_skeleton_reach_on(world, &arm, target, reach))) {
        zox_run(world, zox_id(arm_ik_system));
        zox_run(world, zox_id(transform3_children_system));
        runs++;
    }
    const float miss = float3_distance(zox_getv(hand, Position3D), target);
    const float4 bend = zox_getv(elbow, LocalRotation3D);
    zox_log("[tst] skeleton_reach: after [%i] ik runs the hand misses by [%.4f] of reach [%.4f], elbow w [%.3f]", runs, miss, reach, bend.w);
    zox_tst_check(miss < reach * 0.05f, "the hand missed its target by [%f] (reach [%f])", miss, reach);
    zox_tst_check(fabsf(bend.w) < 0.999f, "the elbow didn't bend");
    const float3 pointing = float4_rotate_float3(zox_getv(hand, Rotation3D), float3_down);
    const float3 wanted = float4_rotate_float3(zox_getv(shoulder, IKTargetRotation), float3_backward);
    const float turn = float3_dot(pointing, wanted);
    zox_log("[tst] skeleton_reach: hand points along its target [%.4f]", turn);
    zox_tst_check(turn > 0.99f, "the hand didn't turn to its target [%f]", turn);
    // its thumb up the target's up, as a held controller's (it was upside down): the right hand rests in the
    //  anatomical position, its thumb its -x, its palm +z (bones/ik ik_hand_rest_to_target)
    const float3 thumb = float4_rotate_float3(zox_getv(hand, Rotation3D), (float3) { -1, 0, 0 });
    const float3 up = float4_rotate_float3(zox_getv(shoulder, IKTargetRotation), float3_up);
    const float roll = float3_dot(thumb, up);
    zox_log("[tst] skeleton_reach: hand's thumb along its target's up [%.4f]", roll);
    zox_tst_check(roll > 0.99f, "the hand is rolled off its target [%f] (upside down at -1)", roll);
    // its palm in, the target's left (a right hand's grip, not a left's mirror)
    const float3 palm = float4_rotate_float3(zox_getv(hand, Rotation3D), (float3) { 0, 0, 1 });
    const float3 left = float4_rotate_float3(zox_getv(shoulder, IKTargetRotation), float3_left);
    zox_log("[tst] skeleton_reach: hand's palm along its target's left [%.4f]", float3_dot(palm, left));
    zox_tst_check(float3_dot(palm, left) > 0.99f, "the hand's palm isn't in [%f]", float3_dot(palm, left));
    // the wrist's turn shared: the forearm's twist about its line, and the hand's on it, each about half
    const float3 line = float3_normalize(zox_getv(hand, LocalPosition3D));
    const float4 forearm_twist = quaternion_twist(zox_getv(elbow, LocalRotation3D), line);
    const float4 hand_twist = quaternion_twist(zox_getv(hand, LocalRotation3D), line);
    const float forearm_angle = 2 * acosf(float_min(1, fabsf(forearm_twist.w)));
    const float hand_angle = 2 * acosf(float_min(1, fabsf(hand_twist.w)));
    zox_log("[tst] skeleton_reach: the wrist's twist, the forearm [%.3f] the hand [%.3f] radians", forearm_angle, hand_angle);
    zox_tst_check(forearm_angle > 0.1f && fabsf(forearm_angle - hand_angle) < 0.25f * float_max(forearm_angle, hand_angle),
        "the forearm didn't share the wrist's twist [%f] [%f]", forearm_angle, hand_angle);
}

void zox_tsts_skeleton_reach(ecs* world) {
    zox_tst_add("skeleton_reach", zox_tst_skeleton_reach_ready, zox_tst_skeleton_reach_check, 30);
    zox_tst_set_setup("skeleton_reach", NULL, 1);
}
