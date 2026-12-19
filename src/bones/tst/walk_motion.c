// tst: walk_motion, a leg's pose and the upper body's lean by how the body moves (sys/arm_swing.c, arm_control.c)
//  - a leg's angles (walk_leg_angles) for fixtures of its motion, the right leg (-x) back and swinging ahead (3/8 of
//    its step) and at its furthest ahead (3/4):
//    - walking: as the walk always was (its thigh its SwingAngle back, the knee a little bent)
//    - running: a longer stride, the swinging leg's knee lifted further, its heel kicked up behind
//    - in the air at a jump's top: tucked, the thigh well up ahead and the knee folded; pushing off, near straight;
//      a long fall, bent and apart
//  - the arm skeleton fixture (arm_skeleton.c) running (RunBlend 1): its chest's lean ahead (skeleton_motion_lean),
//    none walking
//  - run: bash bsh/tst.sh walk_motion
#define zox_tst_walk_motion_swing 25.0f    // a thigh's SwingAngle, degrees (parts/sys/bones.c)

static void zox_tst_walk_motion_leg(const walk_motion* m, float phase, float* thigh, float* knee, float* spread) {
    walk_motion at = *m;
    at.phase = phase;
    walk_leg_angles(zox_tst_walk_motion_swing, -0.1f, &at, 1, thigh, knee, spread);
}

byte zox_tst_walk_motion_ready(ecs* world) {
    if (!zox_tst_arm_skeleton) {
        zox_tst_arm_skeleton_spawn(world, 0);
    }
    return 1;
}

void zox_tst_walk_motion_check(ecs* world) {
    const float back = M_PI * 0.75f, ahead = M_PI * 1.5f;  // the right leg's thigh back swinging ahead, and ahead
    const walk_motion walk = { 0, 1, 0, 0, 0, 0, 0 };
    walk_motion run = walk, top = walk, push = walk, fall = walk;
    run.run = 1;
    top.air = 1;
    push.air = 1;
    push.rise = 1;
    fall.air = 1;
    fall.rise = -1;
    fall.fall = 1;
    float thigh, knee, spread, run_thigh, run_knee, walk_knee;
    zox_tst_walk_motion_leg(&walk, back, &thigh, &walk_knee, &spread);
    zox_tst_walk_motion_leg(&run, back, &run_thigh, &run_knee, &spread);
    zox_log("[tst] walk_motion: back swinging ahead, walking thigh [%.1f] knee [%.1f], running [%.1f] [%.1f]", thigh,
        walk_knee, run_thigh, run_knee);
    const float walk_thigh = zox_tst_walk_motion_swing * sinf(back), lift = -cosf(back);
    zox_tst_check(fabsf(thigh - walk_thigh) < 0.01f && fabsf(walk_knee - (walk_knee_bend + walk_knee_lift * lift)) < 0.01f,
        "walking changed: thigh [%f] knee [%f]", thigh, walk_knee);
    zox_tst_check(run_thigh > thigh * 1.4f, "running, the stride isn't longer [%f]", run_thigh);
    zox_tst_check(run_knee > walk_knee + 30, "running, the heel isn't kicked up behind [%f]", run_knee);
    zox_tst_walk_motion_leg(&walk, ahead, &thigh, &walk_knee, &spread);
    zox_tst_walk_motion_leg(&run, ahead, &run_thigh, &run_knee, &spread);
    zox_tst_check(run_thigh < thigh * 1.4f, "running, the thigh isn't further ahead [%f] walking [%f]", run_thigh, thigh);
    // in the air: the thigh ahead is less x
    zox_tst_walk_motion_leg(&top, back, &thigh, &knee, &spread);
    zox_log("[tst] walk_motion: a jump's top thigh [%.1f] knee [%.1f]", thigh, knee);
    zox_tst_check(thigh < -60 && knee > 90, "at a jump's top the legs aren't tucked: thigh [%f] knee [%f]", thigh, knee);
    zox_tst_walk_motion_leg(&push, back, &thigh, &knee, &spread);
    zox_tst_check(fabsf(thigh) < 25 && knee < 30, "pushing off the legs aren't near straight: thigh [%f] knee [%f]", thigh, knee);
    zox_tst_walk_motion_leg(&fall, back, &thigh, &knee, &spread);
    zox_log("[tst] walk_motion: a long fall's thigh [%.1f] knee [%.1f] spread [%.1f]", thigh, knee, spread);
    zox_tst_check(spread > 10 && knee > 30 && knee < 70 && thigh < 0, "a long fall's legs aren't bent apart: thigh [%f] knee [%f] spread [%f]",
        thigh, knee, spread);
    // the upper body leaned running (the arm skeleton has no legs: its own RunBlend is set again each frame)
    const entity skeleton = zox_tst_arm_skeleton;
    zox_setv(skeleton, RunBlend, 0);
    const float4 still = skeleton_motion_lean(world, skeleton);
    zox_setv(skeleton, RunBlend, 1);
    const float4 leaned = skeleton_motion_lean(world, skeleton);
    const float3 up = float4_rotate_float3(leaned, float3_up);
    const float lean = atan2f(up.z, up.y) * radians_to_degrees;
    zox_log("[tst] walk_motion: running the chest leans [%.1f] degrees ahead", lean);
    zox_tst_check(still.w > 0.9999f, "walking the chest leans [%f]", still.w);
    zox_tst_check(lean > 8 && lean < 25, "running the chest leans [%f] degrees ahead", lean);
}

void zox_tsts_walk_motion(ecs* world) {
    zox_tst_add("walk_motion", zox_tst_walk_motion_ready, zox_tst_walk_motion_check, 30);
    zox_tst_set_setup("walk_motion", NULL, 1);
}
