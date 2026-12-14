// tst: body_joints, a near body's joints stay within their limits (doc/design/physics.md Bodies: joints from generation)
//  - body_sim's villager (a realm of its own, an air chunk's floor): its parts' joints from its parts (parts/sys/bones.c),
//    hinges at the elbows, knees and fingers, balls at the shoulders, hips and neck
//  - walking 2 seconds, every frame each jointed bone's turn is within its limits (joint_limit leaves it as it is)
//  - an elbow bent the wrong way (90 degrees) is turned back to its limit the next frame
//  - joint_limit: a hinge turned past its most stops at it, its off axis swing at its cone; a ball's swing at its cone
//  - run: bash bsh/tst.sh body_joints
int zox_tst_body_joints_frames = 0;
int zox_tst_body_joints_hinges = 0;
int zox_tst_body_joints_balls = 0;
int zox_tst_body_joints_outside = 0;    // frames a bone was past its limits
float zox_tst_body_joints_worst = 0;    // the most one was
float zox_tst_body_joints_elbow = -1;   // the wrong way bent elbow's bend the frame after, radians about its axis
entity zox_tst_body_joints_bent = 0;

// how far a turn is past its joint's limits (0 within)
static float zox_tst_body_joints_past(ecs* world, entity bone) {
    const float4 q = zox_getv(bone, LocalRotation3D);
    const float4 limited = joint_limit(q, zox_getv(bone, JointAxis), zox_getv(bone, JointLimits), zox_getv(bone, JointCone));
    return 2 * acosf(float_min(1, fabsf(float4_dot(q, limited))));
}

// its bend about its axis, radians
static float zox_tst_body_joints_bend(ecs* world, entity bone) {
    const float4 q = zox_getv(bone, LocalRotation3D);
    const float3 axis = zox_getv(bone, JointAxis);
    return 2 * atan2f(q.x * axis.x + q.y * axis.y + q.z * axis.z, q.w);
}

byte zox_tst_body_joints_ready(ecs* world) {
    if (zox_tst_body_sim_stage < 2) {
        zox_tst_body_sim_ready(world);   // its villager near and weighed
        return 0;
    }
    const entity e = zox_tst_body_sim_npc;
    const entity skeleton = get_skeleton(world, e);
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    zox_tst_body_joints_frames++;
    zox_tst_progress(zox_tst_body_joints_frames);
    zox_tst_waiting = "the body walking";
    float3 velocity = zox_getv(e, Velocity3D);
    velocity.x = 2;
    zox_setv(e, Velocity3D, velocity);
    if (zox_tst_body_joints_frames == 60) {
        // the wrong way: an elbow bends -x (bones/sys/arm_swing.c)
        const entity hand = zox_get_link(world, skeleton, HandBoneLink);
        zox_tst_body_joints_bent = zox_valid(hand) ? zox_get_parent(world, hand) : 0;
        if (zox_valid(zox_tst_body_joints_bent) && zox_has(zox_tst_body_joints_bent, JointHinge)) {
            zox_setv(zox_tst_body_joints_bent, LocalRotation3D, quaternion_from_axis_angle(zox_getv(zox_tst_body_joints_bent, JointAxis), 1.57f));
        }
        return 0;
    }
    if (zox_tst_body_joints_frames == 61 && zox_valid(zox_tst_body_joints_bent) && zox_has(zox_tst_body_joints_bent, JointHinge)) {
        zox_tst_body_joints_elbow = zox_tst_body_joints_bend(world, zox_tst_body_joints_bent);
    }
    zox_tst_body_joints_hinges = zox_tst_body_joints_balls = 0;
    byte outside = 0;
    for (int i = 0; i < bones->length; i++) {
        const entity bone = bones->value[i];
        if (!zox_has(bone, Jointed) || !zox_has(bone, JointAxis)) {
            continue;
        }
        zox_tst_body_joints_hinges += zox_has(bone, JointHinge);
        zox_tst_body_joints_balls += zox_has(bone, JointBall);
        const float past = zox_tst_body_joints_past(world, bone);
        zox_tst_body_joints_worst = float_max(zox_tst_body_joints_worst, past);
        outside |= past > 0.01f;
    }
    zox_tst_body_joints_outside += outside;
    return zox_tst_body_joints_frames > 120;
}

void zox_tst_body_joints_check(ecs* world) {
    // a hinge about x, -1 to 1, cone 0.2: turned 2 about x stops at 1; a swing of 0.5 about z stops at 0.2
    const float4 hinge = joint_limit(quaternion_from_axis_angle((float3) { 1, 0, 0 }, 2), (float3) { 1, 0, 0 }, (float2) { -1, 1 }, 0.2f);
    const float4 swung = joint_limit(quaternion_from_axis_angle((float3) { 0, 0, 1 }, 0.5f), (float3) { 1, 0, 0 }, (float2) { -1, 1 }, 0.2f);
    const float hinge_angle = 2 * atan2f(hinge.x, hinge.w);
    const float swing_angle = 2 * acosf(float_min(1, fabsf(swung.w)));
    zox_log("[tst] body_joints: [%i] hinges [%i] balls, [%i] frames past a limit (the most [%.3f]), the wrong way elbow [%.3f], a hinge past [%.3f] swung [%.3f]",
        zox_tst_body_joints_hinges, zox_tst_body_joints_balls, zox_tst_body_joints_outside, zox_tst_body_joints_worst,
        zox_tst_body_joints_elbow, hinge_angle, swing_angle);
    zox_tst_check(zox_tst_body_joints_hinges >= 6 && zox_tst_body_joints_balls >= 7, "joints from generation: [%i] hinges [%i] balls",
        zox_tst_body_joints_hinges, zox_tst_body_joints_balls);
    zox_tst_check(zox_tst_body_joints_outside == 0, "[%i] frames a joint past its limits, the most [%f]",
        zox_tst_body_joints_outside, zox_tst_body_joints_worst);
    zox_tst_check(zox_tst_body_joints_elbow > -3.2f && zox_tst_body_joints_elbow <= 0.31f, "an elbow bent the wrong way stayed [%f]",
        zox_tst_body_joints_elbow);
    zox_tst_check(fabsf(hinge_angle - 1) < 0.001f, "a hinge turned past its most [%f]", hinge_angle);
    zox_tst_check(fabsf(swing_angle - 0.2f) < 0.001f, "a swing past its cone [%f]", swing_angle);
}

void zox_tsts_body_joints(ecs* world) {
    zox_tst_add("body_joints", zox_tst_body_joints_ready, zox_tst_body_joints_check, 60);
    zox_tst_set_setup("body_joints", NULL, 1);
}
