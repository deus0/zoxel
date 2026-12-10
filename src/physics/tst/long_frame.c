// tst: physics_long_frame, a long frame cannot move a clock-paused body or destabilize an unpaused one
//  - two velocity-only bodies, one clock-paused; both resume at a fixed 60 fps, no terrain or game flow
//  - run: bash bsh/tst.sh physics_long_frame
static entity zox_tst_lf_paused = 0;
static entity zox_tst_lf_running = 0;
static int zox_tst_lf_stage = 0;
static int zox_tst_lf_frames = 0;
static float3 zox_tst_lf_pause_at = { 0 };
static float3 zox_tst_lf_running_at = { 0 };
static float3 zox_tst_lf_running_last = { 0 };
static float zox_tst_lf_long_step = 0;      // the unpaused body's largest step in one long frame
static float zox_tst_lf_resume_step = 0;
static float zox_tst_lf_pause_drift = 0;
static float zox_tst_lf_resume_paused = 0;
static float zox_tst_lf_resume_running = 0;

static entity zox_tst_lf_spawn(ecs* world) {
    const entity e = zox_new();
    zox_setv(e, Position3D, float3_zero);
    zox_setv(e, Velocity3D, ((float3) { 1, 0, 0 }));
    zox_setv(e, ClockTime, 0);
    zox_setv(e, ClockDelta, 0);
    zox_setv(e, ClockScale, 1);
    return e;
}

static byte zox_tst_physics_long_frame_ready(ecs* world) {
    zox_tst_progress(zox_tst_lf_stage * 1000 + zox_tst_lf_frames);
    zox_tst_lf_frames++;
    if (zox_tst_lf_stage == 0) {
        if (fabs(zox_delta_time - 1.0 / 60.0) > 1e-9) {
            zox_tst_clock_fix_dt(1.0 / 60.0);
            return 0;
        }
        zox_tst_lf_paused = zox_tst_lf_spawn(world);
        zox_tst_lf_running = zox_tst_lf_spawn(world);
        zox_tst_lf_stage = 1;
        zox_tst_lf_frames = 0;
        return 0;
    }
    if (zox_tst_lf_stage == 1) {
        zox_tst_clock_fix_dt(1.0 / 60.0);
        if (zox_tst_lf_frames < 10) {
            return 0;
        }
        zox_tst_lf_pause_at = zox_getv(zox_tst_lf_paused, Position3D);
        zox_tst_lf_running_at = zox_getv(zox_tst_lf_running, Position3D);
        zox_tst_lf_running_last = zox_tst_lf_running_at;
        zox_setv(zox_tst_lf_paused, ClockScale, 0);
        zox_delta_time_override = 30;
        zox_delta_time_override_count = 2;
        zox_tst_lf_stage = 2;
        zox_tst_lf_frames = 0;
        return 0;
    }
    // each frame's step, the long frames' among them (this runs before the frame's physics: a frame behind)
    if (zox_tst_lf_stage == 2 || zox_tst_lf_stage == 3) {
        const float3 running = zox_getv(zox_tst_lf_running, Position3D);
        zox_tst_lf_long_step = float_max(zox_tst_lf_long_step, running.x - zox_tst_lf_running_last.x);
        zox_tst_lf_running_last = running;
    }
    if (zox_tst_lf_stage == 2) {
        zox_tst_lf_pause_drift = float3_distance(zox_getv(zox_tst_lf_paused, Position3D), zox_tst_lf_pause_at);
        zox_tst_lf_stage = 3;
        zox_tst_lf_frames = 0;
        return 0;
    }
    if (zox_tst_lf_stage == 3) {
        zox_delta_time_override = 30;
        zox_delta_time_override_count = 2;
        zox_tst_lf_pause_drift = float_max(zox_tst_lf_pause_drift,
            float3_distance(zox_getv(zox_tst_lf_paused, Position3D), zox_tst_lf_pause_at));
        if (zox_tst_lf_frames < 10) {
            return 0;
        }
        zox_setv(zox_tst_lf_paused, ClockScale, 1);
        zox_tst_lf_pause_at = zox_getv(zox_tst_lf_paused, Position3D);
        zox_tst_lf_running_at = zox_getv(zox_tst_lf_running, Position3D);
        zox_tst_clock_fix_dt(1.0 / 60.0);
        zox_tst_lf_stage = 4;
        zox_tst_lf_frames = 0;
        return 0;
    }
    zox_tst_clock_fix_dt(1.0 / 60.0);
    if (zox_tst_lf_frames == 1) {
        zox_tst_lf_resume_step = zox_getv(zox_tst_lf_paused, Position3D).x - zox_tst_lf_pause_at.x;
        zox_tst_lf_pause_at = zox_getv(zox_tst_lf_paused, Position3D);
        zox_tst_lf_running_at = zox_getv(zox_tst_lf_running, Position3D);
        return 0;
    }
    if (zox_tst_lf_frames <= 10) {
        return 0;
    }
    zox_tst_lf_resume_paused = zox_getv(zox_tst_lf_paused, Position3D).x - zox_tst_lf_pause_at.x;
    zox_tst_lf_resume_running = zox_getv(zox_tst_lf_running, Position3D).x - zox_tst_lf_running_at.x;
    return 1;
}

static void zox_tst_physics_long_frame_check(ecs* world) {
    const float3 p = zox_getv(zox_tst_lf_paused, Position3D);
    const float3 r = zox_getv(zox_tst_lf_running, Position3D);
    zox_log("[tst] physics_long_frame: long step [%f], resume transition [%f], steady resume [%f %f]",
        zox_tst_lf_long_step, zox_tst_lf_resume_step, zox_tst_lf_resume_paused, zox_tst_lf_resume_running);
    zox_tst_check(zox_tst_float3_finite(p) && zox_tst_float3_finite(r), "a long frame made a position NaN or infinite");
    zox_tst_check(zox_tst_lf_pause_drift == 0, "the clock-paused body moved [%f] during long frames", zox_tst_lf_pause_drift);
    zox_tst_check(zox_tst_lf_long_step <= 0.1f + 1e-5f, "the unpaused body's long step was [%f], over the 0.1s cap",
        zox_tst_lf_long_step);
    zox_tst_check(zox_tst_lf_long_step >= 0.1f - 1e-5f, "the unpaused body's longest step was [%f]: no long frame ran",
        zox_tst_lf_long_step);
    zox_tst_check(zox_tst_lf_resume_step <= 0.1f + 1e-5f, "the resume transition moved [%f], over the 0.1s cap",
        zox_tst_lf_resume_step);
    zox_tst_check(fabsf(zox_tst_lf_resume_paused - 10.0f / 60.0f) < 1e-4f,
        "the paused body resumed at [%f], expected [%f]", zox_tst_lf_resume_paused, 10.0f / 60.0f);
    zox_tst_check(fabsf(zox_tst_lf_resume_running - 10.0f / 60.0f) < 1e-4f,
        "the running body resumed at [%f], expected [%f]", zox_tst_lf_resume_running, 10.0f / 60.0f);
}
