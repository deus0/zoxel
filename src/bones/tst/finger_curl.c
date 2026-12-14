// tst: finger_curl, a finger's segments bend to the palm as its curl closes (bones/eve/finger.c)
//  - the arm skeleton fixture (arm_skeleton.c), a finger of 2 segments and a thumb of 2 under its hand, as a body's are
//    (parts/sys/bones.c): FingerBone, their finger in ByteValue (0 the thumb), their curl in FloatValue
//  - open (0): every segment unturned, the finger's tip straight down the hand (-y)
//  - closed (1): each segment turned its share (finger_segment_bend), the tip to the palm (+z, the hand's space); the
//    thumb's tip across the palm too, to the hand's middle (+x, the thumb on the right hand's outside -x)
//  - run: bash bsh/tst.sh finger_curl
byte zox_tst_finger_curl_stage = 0;
entity zox_tst_finger_curl_tips[2];     // the finger's tip segment, the thumb's
float3 zox_tst_finger_curl_open[2];     // the tips in the hand's space, open
float3 zox_tst_finger_curl_closed[2];   // and closed
float zox_tst_finger_curl_angle = 0;    // the finger's first segment's turn, closed

static entity zox_tst_finger_curl_segment(ecs* world, entity parent, byte finger, float3 local) {
    const float3 position = float3_add(zox_getv(parent, BonePosition), local);
    const entity e = spawn_body_bone(world, prefab_bone, zox_tst_arm_skeleton, parent, position, local, float3_zero);
    zox_add(e, FingerBone);
    zox_setv(e, ByteValue, finger);
    zox_setv(e, FloatValue, 0);
    return e;
}

// a finger's segments (2) down from the hand at x
static entity zox_tst_finger_curl_finger(ecs* world, byte finger, float x) {
    const entity first = zox_tst_finger_curl_segment(world, zox_tst_arm_hand, finger, (float3) { x, -0.04f, 0 });
    return zox_tst_finger_curl_segment(world, first, finger, (float3) { 0, -0.02f, 0 });
}

static void zox_tst_finger_curl_set(ecs* world, entity tip, float curl) {
    zox_setv(tip, FloatValue, curl);
    zox_setv(zox_get_parent(world, tip), FloatValue, curl);
}

// a tip's place in its hand's space
static float3 zox_tst_finger_curl_local(ecs* world, entity tip) {
    const entity hand = zox_tst_arm_hand;
    return float4_rotate_float3(quaternion_inverse(zox_getv(hand, Rotation3D)),
        float3_sub(zox_getv(tip, Position3D), zox_getv(hand, Position3D)));
}

static void zox_tst_finger_curl_measure(ecs* world, float3* tips) {
    zox_run(world, zox_id(transform3_children_system));
    for (byte i = 0; i < 2; i++) {
        tips[i] = zox_tst_finger_curl_local(world, zox_tst_finger_curl_tips[i]);
    }
}

byte zox_tst_finger_curl_ready(ecs* world) {
    if (!zox_tst_arm_skeleton) {
        zox_tst_arm_skeleton_spawn(world, 0);
        zox_setv(zox_get_link(world, zox_tst_arm_skeleton, ShoulderBoneLink), IKWeight, 0);
        zox_tst_finger_curl_tips[0] = zox_tst_finger_curl_finger(world, 1, 0);
        zox_tst_finger_curl_tips[1] = zox_tst_finger_curl_finger(world, 0, -0.03f);
        return 0;
    }
    zox_tst_progress(zox_tst_finger_curl_stage);
    switch (zox_tst_finger_curl_stage++) {
        case 0:
            zox_tst_finger_curl_measure(world, zox_tst_finger_curl_open);
            zox_tst_finger_curl_set(world, zox_tst_finger_curl_tips[0], 1);
            zox_tst_finger_curl_set(world, zox_tst_finger_curl_tips[1], 1);
            return 0;
        case 1:
            zox_tst_finger_curl_measure(world, zox_tst_finger_curl_closed);
            zox_tst_finger_curl_angle = 2 * acosf(fminf(1, fabsf(zox_getv(zox_get_parent(world, zox_tst_finger_curl_tips[0]), LocalRotation3D).w)));
            return 1;
    }
    return 1;
}

void zox_tst_finger_curl_check(ecs* world) {
    (void) world;
    const float3* open = zox_tst_finger_curl_open;
    const float3* closed = zox_tst_finger_curl_closed;
    zox_log("[tst] finger_curl: finger tip open [%.3f %.3f %.3f] closed [%.3f %.3f %.3f], its first segment turned [%.3f]",
        open[0].x, open[0].y, open[0].z, closed[0].x, closed[0].y, closed[0].z, zox_tst_finger_curl_angle);
    zox_log("[tst] finger_curl: thumb tip open [%.3f %.3f %.3f] closed [%.3f %.3f %.3f]",
        open[1].x, open[1].y, open[1].z, closed[1].x, closed[1].y, closed[1].z);
    zox_tst_check(fabsf(open[0].z) < 0.001f && fabsf(open[0].x) < 0.001f && open[0].y < -0.05f,
        "the open finger isn't straight down the hand [%.3f %.3f %.3f]", open[0].x, open[0].y, open[0].z);
    zox_tst_check(fabsf(zox_tst_finger_curl_angle - finger_segment_bend) < 0.01f,
        "a closed segment turned [%.3f], not its share [%.3f]", zox_tst_finger_curl_angle, finger_segment_bend);
    zox_tst_check(closed[0].z > 0.015f, "the closed finger's tip isn't at the palm (+z) [%.3f]", closed[0].z);
    zox_tst_check(closed[0].y > open[0].y + 0.015f, "the closed finger's tip didn't come up [%.3f to %.3f]", open[0].y, closed[0].y);
    zox_tst_check(closed[1].x > open[1].x + 0.01f, "the closed thumb didn't cross the palm [%.3f to %.3f]", open[1].x, closed[1].x);
    zox_tst_check(closed[1].z > 0.005f, "the closed thumb's tip isn't to the palm (+z) [%.3f]", closed[1].z);
}

void zox_tsts_finger_curl(ecs* world) {
    zox_tst_add("finger_curl", zox_tst_finger_curl_ready, zox_tst_finger_curl_check, 60);
    zox_tst_set_setup("finger_curl", NULL, 1);
}
