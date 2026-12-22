// tst: mixer_costs, what mixing 64 playing sounds costs a frame (doc/stats/sounds.md), logged, never asserted
//  - each system (sys/mix.c) on one thread, then the most a thread has with the rows split across the world's workers
//  - still sounds, then 3D ones whose sources move (read at a speed)
//  - the device's callback: a block of 1024 samples copied out
//  - run: bash bsh/tst.sh mixer_costs (--release for release numbers)
#define zox_tst_mixer_costs_sounds 64
#define zox_tst_mixer_costs_frames 100

static inline double zox_tst_mixer_costs_ms(struct timespec from) {
    struct timespec to;
    clock_gettime(CLOCK_MONOTONIC, &to);
    return (to.tv_sec - from.tv_sec) * 1000.0 + (to.tv_nsec - from.tv_nsec) / 1000000.0;
}

static inline double zox_tst_mixer_costs_run(ecs* world, entity system) {
    struct timespec from;
    clock_gettime(CLOCK_MONOTONIC, &from);
    zox_run(world, system);
    return zox_tst_mixer_costs_ms(from);
}

static void zox_tst_mixer_costs_play(ecs* world, const char* name, int count, byte moving) {
    static float samples[MAX_SOUND_DATA];
    static float out[2 * 1024];
    for (uint j = 0; j < MAX_SOUND_DATA; j++) {
        samples[j] = 0.01f * sinf(j * 0.05f);
    }
    zox_tst_stop_sounds(world);
    entity sources[zox_tst_mixer_costs_sounds];
    for (int i = 0; i < count; i++) {
        const entity e = zox_tst_play(world, samples, MAX_SOUND_DATA, NULL, 0);
        sources[i] = zox_new();
        zox_set(sources[i], Position3D, {{ i - 32, 0, -10 }});
        if (moving) {
            set_sound_source(world, e, sources[i]);
        }
    }
    double read = 0, gain = 0, sum = 0, slowest = 0, callback = 0;
    for (int f = 0; f < zox_tst_mixer_costs_frames; f++) {
        for (int i = 0; i < count; i++) {
            zox_set(sources[i], Position3D, {{ i - 32, 0, -10 + 0.05f * f }});
        }
        const double read_ms = zox_tst_mixer_costs_run(world, zox_id(sound_read_system));
        const double gain_ms = zox_tst_mixer_costs_run(world, zox_id(sound_gain_system));
        const double sum_ms = zox_tst_mixer_costs_run(world, zox_id(mixer_sum_system));
        read += read_ms;
        gain += gain_ms;
        sum += sum_ms;
        slowest = fmax(slowest, read_ms + gain_ms + sum_ms);
        struct timespec from;
        clock_gettime(CLOCK_MONOTONIC, &from);
        zox_mixer_stream(out, 1024);
        callback += zox_tst_mixer_costs_ms(from);
    }
    zox_tst_check(zox_tst_sounds_playing(world) == count, "[%i] sounds were playing", zox_tst_sounds_playing(world));
    const int threads = zox_stage_count(world);
    const int most = (count + threads - 1) / threads;
    const double frames = zox_tst_mixer_costs_frames;
    char what[64];
    #define zox_tst_mixer_costs_log(part, ms) {\
        snprintf(what, sizeof(what), "%s_%s", name, part);\
        zox_tst_perf(what, ms, "ms");\
    }
    zox_tst_mixer_costs_log("read", read / frames);
    zox_tst_mixer_costs_log("gain", gain / frames);
    zox_tst_mixer_costs_log("sum", sum / frames);
    zox_tst_mixer_costs_log("total", (read + gain + sum) / frames);
    zox_tst_mixer_costs_log("total_slowest", slowest);
    zox_tst_mixer_costs_log("a_thread", count ? (read + gain) / frames * most / count : 0);
    zox_tst_mixer_costs_log("callback_block", callback / frames);
    zox_log("[tst] [%s] [%i] sounds, [%i] a thread of [%i]", name, count, most, threads);
    for (int i = 0; i < count; i++) {
        zox_delete(sources[i]);
    }
}

static void zox_tst_mixer_costs_check(ecs* world) {
    zox_tst_mixing_begin(world);
    zox_tst_mixer_costs_play(world, "none", 0, 0);
    zox_tst_mixer_costs_play(world, "still", zox_tst_mixer_costs_sounds, 0);
    zox_tst_mixer_costs_play(world, "moving", zox_tst_mixer_costs_sounds, 1);
    zox_tst_mixing_end(world);
}

static void zox_tsts_mixer_costs() {
    zox_tst_add("mixer_costs", zox_tst_sound_mixer_ready, zox_tst_mixer_costs_check, 60);
    zox_tst_set_setup("mixer_costs", NULL, 1);
    zox_tst_set_perf("mixer_costs");
}
