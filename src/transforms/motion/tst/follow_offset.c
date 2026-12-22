// tst: follow_offset, a follower eases to its target's position plus an offset (motion/sys/follow.c)
//  - a target (turned M_PI/2) and a follower at the same pose with FollowOffset { 0, 0, 2 }, linked to the target
//  - the system runs directly: one run eases a step, 180 more settle the first pose
//  - then the target is moved and turned M_PI, 180 more runs settle the second pose
//  - run: bash bsh/tst.sh follow_offset

static byte zox_tst_follow_offset_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_follow_offset_check(ecs* world) {
    const entity target = zox_new();
    zox_set(target, Position3D, { (float3) { 10, 2, -4 } });
    zox_set(target, Rotation3D, { quaternion_from_axis_angle(float3_up, M_PI / 2) });
    const entity follower = zox_new();
    zox_set(follower, Position3D, { (float3) { 10, 2, -4 } });
    zox_set(follower, Rotation3D, { quaternion_identity });
    zox_set(follower, FollowOffset, { (float3) { 0, 0, 2 } });
    zox_set_link(world, follower, FollowTargetLink, target);
    const float3 start = zox_getv(follower, Position3D);
    const float3 first_expected = float3_add(zox_getv(target, Position3D),
        float4_rotate_float3(zox_getv(target, Rotation3D), zox_getv(follower, FollowOffset)));
    const double previous_dt = zox_delta_time;
    zox_delta_time = 1.0 / 60.0;
    zox_run(world, zox_id(follow_pose_system));
    // one run eases a step: the follower has moved but isn't at its pose yet (it eases, no snap)
    const float3 one = zox_getv(follower, Position3D);
    zox_tst_check(float3_distance(one, start) > 0 && float3_distance(one, first_expected) > 0.05f,
        "one run eased the follower [%f] but it is [%f] from its target's offset",
        float3_distance(one, start), float3_distance(one, first_expected));
    for (int i = 0; i < 180; i++) zox_run(world, zox_id(follow_pose_system));
    const float3 first = zox_getv(follower, Position3D);
    zox_tst_check(float3_distance(first, first_expected) < 0.05f,
        "the follower is [%f] from its target's offset", float3_distance(first, first_expected));
    zox_setv(target, Position3D, ((float3) { 12, 2, -4 }));
    zox_setv(target, Rotation3D, quaternion_from_axis_angle(float3_up, M_PI));
    for (int i = 0; i < 180; i++) zox_run(world, zox_id(follow_pose_system));
    const float3 second_expected = float3_add(zox_getv(target, Position3D),
        float4_rotate_float3(zox_getv(target, Rotation3D), zox_getv(follower, FollowOffset)));
    const float3 second = zox_getv(follower, Position3D);
    zox_tst_check(float3_distance(second, second_expected) < 0.05f,
        "the follower is [%f] from its target's offset", float3_distance(second, second_expected));
    zox_delta_time = previous_dt;
    zox_delete(target);
    zox_delete(follower);
}
