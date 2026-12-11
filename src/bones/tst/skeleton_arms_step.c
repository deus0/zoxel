// tst: skeleton_arms_step, a skeleton's arms swing in step after one was raised (bones/sys/arm_control.c)
//  - the arm skeleton fixture (arm_skeleton.c) and a left arm on it: no game, realm, body or player
//  - walking (WalkState held) at a fixed dt (zox_delta_time_override, the same frames every run), its shoulder raised
//    (as attacking does) for 0.7s, lowered, then until the arms swing in step 20 frames running (a 300 frame cap)
//  - its two shoulders swing mirrored: their swing angles (x) sum near 0
//    (each limb kept its own phase, the raised arm's stopped, after it they swung out of step)
//  - run: bash bsh/tst.sh skeleton_arms_step
#define zox_tst_skeleton_arms_dt (1.0 / 60.0)
entity zox_tst_skeleton_arms_left = 0;
int zox_tst_skeleton_arms_frames = -1;
byte zox_tst_skeleton_arms_raised = 0;     // the raised arm left the walk (shoulder_raise_system: SwingState 0)
int zox_tst_skeleton_arms_step = 0;     // frames running the arms swung mirrored since it was lowered
float zox_tst_skeleton_arms_widest = 0;    // the right arm's widest swing since

// its swing about x, from the quaternion (euler angles near 90 degrees come out uneven)
static inline float zox_tst_skeleton_arms_swing(ecs* world, entity shoulder) {
    const float4 q = zox_getv(shoulder, LocalRotation3D);
    float angle = 2 * atan2f(q.x, q.w);
    angle -= angle > M_PI ? 2 * M_PI : angle < -M_PI ? -2 * M_PI : 0;
    return angle;
}

byte zox_tst_skeleton_arms_step_ready(ecs* world) {
    zox_delta_time_override = zox_tst_skeleton_arms_dt;
    zox_delta_time_override_count = 2;
    if (!zox_tst_skeleton_arms_left) {
        zox_tst_arm_skeleton_spawn(world, 0);
        // the left arm, the right's mirror (a generated body's, parts/sys/bones.c)
        zox_tst_skeleton_arms_left = spawn_body_bone(world, prefab_bone, zox_tst_arm_skeleton, zox_tst_arm_chest,
            (float3) { 0.18f, 0.42f, 0 }, (float3) { 0.18f, 0.42f, 0 }, float3_zero);
        zox_add(zox_tst_skeleton_arms_left, ShoulderBone);
        zox_setv(zox_tst_skeleton_arms_left, SwingState, 1);
        zox_setv(zox_tst_skeleton_arms_left, SwingAngle, 28);
        const entity elbow = spawn_body_bone(world, prefab_bone, zox_tst_arm_skeleton, zox_tst_skeleton_arms_left,
            (float3) { 0.18f, 0.26f, 0 }, (float3) { 0, -0.16f, 0 }, float3_zero);
        zox_add(elbow, ArmBone);
        return 0;
    }
    // from the first frame run at the fixed dt
    if (zox_tst_skeleton_arms_frames < 0 && fabs(zox_delta_time - zox_tst_skeleton_arms_dt) > 1e-9) {
        return 0;
    }
    const int f = ++zox_tst_skeleton_arms_frames;
    zox_tst_progress(f);
    zox_tst_waiting = "the arms to swing";
    // walking, where the swing is quick and an arm out of step shows
    zox_setv(zox_tst_arm_skeleton, WalkState, 1);
    const byte raise = f > 10 && f < 52;
    zox_setv(zox_tst_arm_skeleton, RaiseShoulder, raise);
    zox_tst_skeleton_arms_raised |= raise && !zox_getv(zox_tst_arm_shoulder, SwingState);
    if (f > 52) {
        const float sum = zox_tst_skeleton_arms_swing(world, zox_tst_arm_shoulder) + zox_tst_skeleton_arms_swing(world, zox_tst_skeleton_arms_left);
        zox_tst_skeleton_arms_widest = fmaxf(zox_tst_skeleton_arms_widest, fabsf(zox_tst_skeleton_arms_swing(world, zox_tst_arm_shoulder)));
        zox_tst_skeleton_arms_step = fabsf(sum) < 0.05f ? zox_tst_skeleton_arms_step + 1 : 0;
    }
    return zox_tst_skeleton_arms_step >= 20 || f >= 300;
}

void zox_tst_skeleton_arms_step_check(ecs* world) {
    const float right = zox_tst_skeleton_arms_swing(world, zox_tst_arm_shoulder);
    const float left = zox_tst_skeleton_arms_swing(world, zox_tst_skeleton_arms_left);
    zox_log("[tst] shoulder swings [%.3f] [%.3f], sum [%.3f] after [%i] frames", right, left, right + left, zox_tst_skeleton_arms_frames);
    zox_tst_check(zox_tst_skeleton_arms_raised, "the right arm was never raised out of the walk");
    zox_tst_check(zox_tst_skeleton_arms_widest > 0.1f, "the arms didn't swing, at most [%.3f]", zox_tst_skeleton_arms_widest);
    zox_tst_check(zox_tst_skeleton_arms_step >= 20, "the arms never swung in step 20 frames running [%i]", zox_tst_skeleton_arms_step);
    zox_tst_check(fabsf(right + left) < 0.05f, "the arms swing out of step [%.3f] [%.3f]", right, left);
}

void zox_tsts_skeleton_arms_step(ecs* world) {
    zox_tst_add("skeleton_arms_step", zox_tst_skeleton_arms_step_ready, zox_tst_skeleton_arms_step_check, 30);
    zox_tst_set_setup("skeleton_arms_step", NULL, 1);
}
