// timing: clocks, a life in seconds and timers, headless
//  - clock_chain: a realm's clock (scale 1), its terrain's (0.5, ClockLink to the realm), a thing's (2, ClockLink to the
//    terrain): each moves by the scales up its chain, so the thing keeps the realm's time and the terrain half; with
//    the realm's scale 0 (paused) all three stop
//  - destroy_in_time: a life of 0.05s is deleted, one of 0 (none) and one of 60s stay
//  - timer_tick: a timer of 0.05s ticks (TimerState 1 for a frame), then rearms and ticks again
//  - run: bash bsh/tst.sh clock_chain

// clock_chain
static entity zox_tst_chain[3];     // realm, terrain, thing
static byte zox_tst_clock_stage = 0;
static int zox_tst_clock_frames = 0;
static double zox_tst_clock_paused_at[3];
static float zox_tst_clock_paused_delta[3];

static entity zox_tst_clock_new(ecs* world, float scale, entity follows) {
    const entity e = zox_new();
    zox_setv(e, ClockTime, 0);
    zox_setv(e, ClockDelta, 0);
    zox_setv(e, ClockScale, scale);
    if (follows) {
        zox_set_link(world, e, ClockLink, follows);
    }
    return e;
}

static byte zox_tst_clock_chain_ready(ecs* world) {
    zox_tst_waiting = "the clocks to run, then to stop paused";
    if (zox_tst_clock_stage == 0) {
        zox_tst_chain[0] = zox_tst_clock_new(world, 1, 0);
        zox_tst_chain[1] = zox_tst_clock_new(world, 0.5f, zox_tst_chain[0]);
        zox_tst_chain[2] = zox_tst_clock_new(world, 2, zox_tst_chain[1]);
        zox_tst_clock_stage = 1;
        return 0;
    }
    zox_tst_clock_frames++;
    zox_tst_progress(zox_getv(zox_tst_chain[0], ClockTime) + zox_tst_clock_stage * 1000);
    if (zox_tst_clock_stage == 1 && zox_tst_clock_frames >= 30) {
        zox_setv(zox_tst_chain[0], ClockScale, 0);     // the realm pauses
        zox_tst_clock_stage = 2;
        return 0;
    }
    if (zox_tst_clock_stage == 2) {
        // a frame for the pause to reach every clock, then their times are kept to compare
        for (int i = 0; i < 3; i++) {
            zox_tst_clock_paused_at[i] = zox_getv(zox_tst_chain[i], ClockTime);
        }
        zox_tst_clock_stage = 3;
        zox_tst_clock_frames = 0;
        return 0;
    }
    if (zox_tst_clock_stage == 3 && zox_tst_clock_frames >= 10) {
        for (int i = 0; i < 3; i++) {
            zox_tst_clock_paused_delta[i] = zox_getv(zox_tst_chain[i], ClockDelta);
        }
        return 1;
    }
    return 0;
}

static void zox_tst_clock_chain_check(ecs* world) {
    double times[3];
    for (int i = 0; i < 3; i++) {
        times[i] = zox_getv(zox_tst_chain[i], ClockTime);
    }
    zox_tst_check(times[0] > 0, "the realm's clock didn't run [%.4f]", times[0]);
    zox_tst_check(fabs(times[1] - times[0] * 0.5) < 1e-4,
        "the terrain's clock [%.4f] isn't half its realm's [%.4f]", times[1], times[0]);
    zox_tst_check(fabs(times[2] - times[0]) < 1e-4,
        "the thing's clock [%.4f] (2 x its terrain's 0.5) isn't its realm's [%.4f]", times[2], times[0]);
    for (int i = 0; i < 3; i++) {
        zox_tst_check(times[i] == zox_tst_clock_paused_at[i], "clock [%i] ran on while paused, [%.4f] to [%.4f]", i,
            zox_tst_clock_paused_at[i], times[i]);
        zox_tst_check(zox_tst_clock_paused_delta[i] == 0, "clock [%i]'s delta paused is [%.4f], not 0", i,
            zox_tst_clock_paused_delta[i]);
    }
    for (int i = 0; i < 3; i++) {
        zox_delete(zox_tst_chain[i]);
    }
}

// destroy_in_time
static entity zox_tst_life[3];     // 0.05s, none (0), 60s
static int zox_tst_life_frames = 0;

static byte zox_tst_destroy_in_time_ready(ecs* world) {
    zox_tst_waiting = "the short life to end";
    if (!zox_tst_life[0]) {
        const double lives[3] = { 0.05, 0, 60 };
        for (int i = 0; i < 3; i++) {
            zox_tst_life[i] = zox_new();
            zox_setv(zox_tst_life[i], DestroyInTime, lives[i]);
        }
        return 0;
    }
    zox_tst_life_frames++;
    zox_tst_progress(zox_alive(zox_tst_life[0]) ? -zox_getv(zox_tst_life[0], DestroyInTime) : zox_tst_life_frames);
    // a few frames past its end, so a life of 0 had as long to be wrongly ended
    return !zox_alive(zox_tst_life[0]) && zox_tst_life_frames >= 10;
}

static void zox_tst_destroy_in_time_check(ecs* world) {
    zox_tst_check(!zox_alive(zox_tst_life[0]), "a life of 0.05s wasn't ended");
    zox_tst_check(zox_alive(zox_tst_life[1]), "a life of 0 (none) was ended");
    zox_tst_check(zox_alive(zox_tst_life[2]), "a life of 60s was ended after [%i] frames", zox_tst_life_frames);
    zox_tst_check(zox_alive(zox_tst_life[2]) && zox_getv(zox_tst_life[2], DestroyInTime) < 60,
        "a life of 60s didn't count down");
    zox_delete(zox_tst_life[1]);
    zox_delete(zox_tst_life[2]);
}

// timer_tick
static entity zox_tst_timer = 0;
static int zox_tst_timer_ticks = 0, zox_tst_timer_frames = 0;

static byte zox_tst_timer_tick_ready(ecs* world) {
    zox_tst_waiting = "the timer to tick twice";
    if (!zox_tst_timer) {
        zox_tst_timer = zox_new();
        zox_setv(zox_tst_timer, TimerRate, 0.05);
        zox_setv(zox_tst_timer, TimerTime, 0);
        zox_setv(zox_tst_timer, TimerState, 0);
        return 0;
    }
    zox_tst_timer_frames++;
    zox_tst_timer_ticks += zox_getv(zox_tst_timer, TimerState);
    zox_tst_progress(zox_tst_timer_ticks * 10 - zox_getv(zox_tst_timer, TimerTime));
    return zox_tst_timer_ticks >= 2;
}

static void zox_tst_timer_tick_check(ecs* world) {
    zox_tst_check(zox_tst_timer_ticks >= 2, "the timer ticked [%i] times", zox_tst_timer_ticks);
    zox_tst_check(zox_tst_timer_frames > 2, "the timer ticked twice in [%i] frames, not after its rate",
        zox_tst_timer_frames);
    zox_delete(zox_tst_timer);
}

void zox_tsts_timing() {
    zox_tst_add("clock_chain", zox_tst_clock_chain_ready, zox_tst_clock_chain_check, 10);
    zox_tst_set_setup("clock_chain", NULL, 1);
    zox_tst_add("destroy_in_time", zox_tst_destroy_in_time_ready, zox_tst_destroy_in_time_check, 10);
    zox_tst_set_setup("destroy_in_time", NULL, 1);
    zox_tst_add("timer_tick", zox_tst_timer_tick_ready, zox_tst_timer_tick_check, 10);
    zox_tst_set_setup("timer_tick", NULL, 1);
}
