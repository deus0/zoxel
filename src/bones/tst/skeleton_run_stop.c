// manual test: skeleton_run_stop, a run let go eases the head back up from its lean (bones/sys/arm_control.c): a first
//  person view is on it
//  - the arm skeleton fixture (arm_skeleton.c) and a leg on it: no game, realm, body or player
//  - its owner's speed set at a fixed dt: a run, slowed to a walk, a run, slowed to a stop, each as friction slows it
//  - its head's never faster against its owner than zox_tst_run_stop_fastest, leans as it runs, ends upright
//  - run: bash bsh/tst.sh skeleton_run_stop
#define zox_tst_run_stop_dt (1.0 / 60.0)
#define zox_tst_run_stop_leg 60             // frames of each
#define zox_tst_run_stop_fastest 1.0f       // metres a second
static int zox_tst_run_stop_frame = -1;
static float zox_tst_run_stop_most = 0, zox_tst_run_stop_lean = 0, zox_tst_run_stop_last = 0;

static byte zox_tst_run_stop_ready(ecs* world) {
    zox_delta_time_override = zox_tst_run_stop_dt;
    zox_delta_time_override_count = 2;
    if (!zox_tst_arm_skeleton) {
        zox_tst_arm_skeleton_spawn(world, 0);
        zox_setv(zox_tst_arm_owner, Velocity3D, float3_zero);
        const entity thigh = zox_tst_arm_bone(world, zox_tst_arm_hips, (float3) { 0.1f, -0.1f, 0 }, (float3) { 0.1f, 0, 0 });
        zox_add(thigh, ThighBone);
        zox_setv(thigh, SwingState, 1);
        zox_setv(thigh, SwingAngle, 25);
        const entity shin = zox_tst_arm_bone(world, thigh, (float3) { 0.1f, -0.3f, 0 }, (float3) { 0, -0.2f, 0 });
        zox_tst_arm_bone(world, shin, (float3) { 0.1f, -0.5f, 0 }, (float3) { 0, -0.2f, 0 });
        return 0;
    }
    if (zox_tst_run_stop_frame < 0 && fabs(zox_delta_time - zox_tst_run_stop_dt) > 1e-9) {
        return 0;
    }
    const int f = ++zox_tst_run_stop_frame;
    zox_tst_progress(f);
    zox_tst_waiting = "the run let go";
    const float speeds[4] = { 3, 1.2f, 3, 0 };
    const int part = f / zox_tst_run_stop_leg;
    const float ahead = zox_getv(zox_tst_arm_head, Position3D).z - zox_getv(zox_tst_arm_owner, Position3D).z;
    if (f > 1) {
        zox_tst_run_stop_most = fmaxf(zox_tst_run_stop_most, fabsf(ahead - zox_tst_run_stop_last) / (float) zox_tst_run_stop_dt);
    }
    zox_tst_run_stop_lean = fmaxf(zox_tst_run_stop_lean, ahead);
    zox_tst_run_stop_last = ahead;
    if (part >= 4) {
        return 1;
    }
    float3 velocity = zox_getv(zox_tst_arm_owner, Velocity3D);
    velocity.z = velocity.z < speeds[part] ? speeds[part] : fmaxf(speeds[part], velocity.z * 0.9f);
    zox_setv(zox_tst_arm_owner, Velocity3D, velocity);
    zox_setv(zox_tst_arm_skeleton, WalkState, speeds[part] > 0);
    return 0;
}

static void zox_tst_run_stop_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] skeleton_run_stop: the head [%.3f]m ahead running, [%.3f] stopped, at most [%.2f]m a second",
        zox_tst_run_stop_lean, zox_tst_run_stop_last, zox_tst_run_stop_most);
    zox_tst_check(zox_tst_run_stop_lean > 0.05f, "it never leant running [%.3f]", zox_tst_run_stop_lean);
    zox_tst_check(fabsf(zox_tst_run_stop_last) < 0.01f, "stopped, it still leans [%.3f]", zox_tst_run_stop_last);
    zox_tst_check(zox_tst_run_stop_most < zox_tst_run_stop_fastest, "the head moved [%.2f]m a second", zox_tst_run_stop_most);
}

void zox_tsts_skeleton_run_stop(ecs* world) {
    zox_tst_add("skeleton_run_stop", zox_tst_run_stop_ready, zox_tst_run_stop_check, 90);
    zox_tst_set_manual("skeleton_run_stop");
    zox_tst_set_setup("skeleton_run_stop", NULL, 1);
}
