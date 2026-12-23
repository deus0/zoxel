// shared by the physics tests (and src/terrains/voxel/collisions/tst)
//  - every frame of a test runs at a fixed delta time (zox_delta_time_override), so a test
//      knows exactly what the systems were given, and runs the same on any machine
//  - ready runs once after every world update, so each ready call after spawning = one frame
//  - two kinds of checks per body:
//      model: a frame by frame copy of what the systems should do, a tight match, catches
//          a system that's missing, runs twice, or in the wrong order
//      analytic: real physics (closed form answers), within the error a step of dt adds,
//          catches a model that's wrong in the same way the systems are

// the accuracy tests run for zox_tst_physics_seconds at zox_tst_physics_dt, 60fps unless a
// frame rate variant's setup (i.e. physics3_motion_10fps) changes it before boot
double zox_tst_physics_dt = 1.0 / 60.0;
#define zox_tst_physics_seconds 2.0

static inline byte zox_tst_physics_done(const double time, const double seconds) {
    return time >= seconds - 1e-6;
}

void zox_tst_physics_10fps() { zox_tst_physics_dt = 1.0 / 10.0; }
void zox_tst_physics_30fps() { zox_tst_physics_dt = 1.0 / 30.0; }
void zox_tst_physics_120fps() { zox_tst_physics_dt = 1.0 / 120.0; }

typedef struct {
    int frame;              // frames run since spawning
    double time;            // simulated seconds, the sum of those frames' dt
    double dt;              // the fixed dt asked for
    double next_dt;         // the dt the next frame will run at
    int dt_mismatches;      // frames that didn't run at it
} zox_tst_clock;

// NOTE: iterate_time_system runs at zoxp_end, so zox_delta_time read after a frame is the
//  dt the NEXT frame's physics will use (the one that just ran used the value read before)

static inline void zox_tst_clock_fix_dt(const double dt) {
    zox_delta_time_override = dt;
    zox_delta_time_override_count = 2;
}

// call before spawning, returns 1 once the next frame will run at the fixed dt (a frame later)
static inline byte zox_tst_clock_prepare(zox_tst_clock* clock, const double dt) {
    zox_tst_clock_fix_dt(dt);
    if (fabs(zox_delta_time - dt) > 1e-9) {
        return 0;
    }
    *clock = (zox_tst_clock) { 0, 0, dt, zox_delta_time, 0 };
    return 1;
}

// call once per ready after spawning: counts the frame that just ran, returns the dt it ran at
static inline double zox_tst_clock_tick(zox_tst_clock* clock) {
    const double dt = clock->next_dt;
    clock->next_dt = zox_delta_time;
    if (fabs(dt - clock->dt) > 1e-9) {
        clock->dt_mismatches++;
    }
    clock->frame++;
    clock->time += dt;
    zox_tst_clock_fix_dt(clock->dt);
    zox_tst_progress(clock->frame);
    return dt;
}

static inline void zox_tst_clock_check(const zox_tst_clock* clock, const char* label) {
    zox_log("[tst] [%s] ran [%i] frames at dt [%.4fs] ([%.0ffps]), [%.2fs]", label, clock->frame, clock->dt, 1.0 / clock->dt, clock->time);
    zox_tst_check(!clock->dt_mismatches,
        "[%s] [%i/%i] frames didn't run at the fixed dt [%f]",
        label,
        clock->dt_mismatches,
        clock->frame,
        clock->dt);
}

// relative-ish closeness, so big and small values get a fair tolerance
static inline byte zox_tst_near(const float a, const float b, const float tolerance) {
    return fabsf(a - b) <= tolerance * (1.0f + fabsf(b));
}

static inline float zox_tst_float2_length(const float2 a) {
    return sqrtf(a.x * a.x + a.y * a.y);
}

static inline float zox_tst_float2_error(const float2 a, const float2 b) {
    const float x = a.x - b.x;
    const float y = a.y - b.y;
    return sqrtf(x * x + y * y);
}

static inline float zox_tst_float3_error(const float3 a, const float3 b) {
    return float3_length(float3_subtract(a, b));
}

// q and -q are the same rotation
static inline float zox_tst_quaternion_error(const float4 a, const float4 b) {
    const float4 d1 = { a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w };
    const float4 d2 = { a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w };
    const float e1 = sqrtf(d1.x * d1.x + d1.y * d1.y + d1.z * d1.z + d1.w * d1.w);
    const float e2 = sqrtf(d2.x * d2.x + d2.y * d2.y + d2.z * d2.z + d2.w * d2.w);
    return e1 < e2 ? e1 : e2;
}

static inline float zox_tst_quaternion_length(const float4 q) {
    return sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
}

// difference between two angles, ignoring whole turns, in [0, pi]
static inline double zox_tst_angle_error(const double a, const double b) {
    return fabs(remainder(a - b, 2 * M_PI));
}

static inline byte zox_tst_float3_finite(const float3 v) {
    return isfinite(v.x) && isfinite(v.y) && isfinite(v.z);
}

static inline byte zox_tst_float4_finite(const float4 v) {
    return isfinite(v.x) && isfinite(v.y) && isfinite(v.z) && isfinite(v.w);
}

static inline float zox_tst_median(double* values, const int count) {
    // insertion sort, tests sample a few hundred frames at most
    for (int i = 1; i < count; i++) {
        const double v = values[i];
        int j = i - 1;
        while (j >= 0 && values[j] > v) {
            values[j + 1] = values[j];
            j--;
        }
        values[j + 1] = v;
    }
    if (!count) {
        return 0;
    }
    return (float) values[count / 2];
}

// one step of the physics phase now, on this thread: every system of zoxp_physics, in the order they were added
//  - a test names no collision system, so one moved to another module or split in two is still run and timed
//  - returns the ms it took; *moves_ms: the part the bodies' own moves took (forces, linear and spin steps), the rest
//    is their collisions
//  - set zox_delta_time first
static inline double zox_tst_physics_phase(ecs* world, double* moves_ms) {
    const entity moves[] = { zox_id(gravity2d_system), zox_id(acceleration2d_system), zox_id(gravity3_system),
        zox_id(acceleration3_system), zox_id(friction3_system), zox_id(balance3_system), zox_id(spin3_system),
        zox_id(spin3_damped_system) };
    double total = 0;
    *moves_ms = 0;
    for (int i = 0; i < zox_systems_count; i++) {
        const entity system = zox_systems[i];
        if (!zox_has_id(system, zoxp_physics)) {
            continue;
        }
        const double begin = get_time_ms();
        zox_run(world, system);
        const double ms = get_time_ms() - begin;
        total += ms;
        for (int m = 0; m < (int) (sizeof(moves) / sizeof(moves[0])); m++) {
            if (moves[m] == system) {
                *moves_ms += ms;
            }
        }
    }
    return total;
}

// a crowd's collisions a frame, over several runs: the average, the slowest run and the slowest frame, ns a body
typedef struct {
    zox_tst_bench runs;
    zox_tst_bench frames;
    double run_ms;
    int run_frames;
} zox_tst_crowd;

// runs a frame of the physics phase for a crowd, a run every `frames` of them
static inline void zox_tst_crowd_step(ecs* world, zox_tst_crowd* crowd, const int bodies, const int frames) {
    double moves_ms;
    const double ms = zox_tst_physics_phase(world, &moves_ms) - moves_ms;
    zox_tst_bench_add(&crowd->frames, ms, bodies);
    crowd->run_ms += ms;
    if (++crowd->run_frames == frames) {
        zox_tst_bench_add(&crowd->runs, crowd->run_ms, (double) bodies * frames);
        crowd->run_ms = 0;
        crowd->run_frames = 0;
    }
}

static inline void zox_tst_crowd_log(const zox_tst_crowd* crowd, const char* what, const int bodies) {
    char unit[128];
    snprintf(unit, sizeof(unit), "ns a body, slowest run [%.1f], slowest frame [%.1f], [%i] bodies [%.2fms] a frame",
        crowd->runs.slowest, crowd->frames.slowest, bodies, zox_tst_bench_average(&crowd->runs) * bodies / 1000000.0);
    zox_tst_perf(what, zox_tst_bench_average(&crowd->runs), unit);
}
