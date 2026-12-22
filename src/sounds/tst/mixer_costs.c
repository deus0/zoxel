// tst: mixer_costs, what mixing 64 playing sounds costs (doc/stats/sounds.md), logged, never asserted
//  - the audio callback (zox_mixer_render): a device's block of 1024 samples, of 64 voices playing
//  - run: bash bsh/tst.sh mixer_costs (--release for release numbers)
#define zox_tst_mixer_costs_sounds 64
#define zox_tst_mixer_costs_blocks 100

static inline double zox_tst_mixer_costs_ms(struct timespec from) {
    struct timespec to;
    clock_gettime(CLOCK_MONOTONIC, &to);
    return (to.tv_sec - from.tv_sec) * 1000.0 + (to.tv_nsec - from.tv_nsec) / 1000000.0;
}

static void zox_tst_mixer_costs_check(ecs* world) {
    (void) world;
    static float samples[MAX_SOUND_DATA];
    static float out[2 * 1024];
    for (uint j = 0; j < MAX_SOUND_DATA; j++) {
        samples[j] = 0.01f * sinf(j * 0.05f);
    }
    dispose_mixer();
    for (int i = 0; i < zox_tst_mixer_costs_sounds; i++) {
        zox_mixer_play(samples, MAX_SOUND_DATA, NULL);
    }
    double total = 0, slowest = 0;
    for (int i = 0; i < zox_tst_mixer_costs_blocks; i++) {
        struct timespec from;
        clock_gettime(CLOCK_MONOTONIC, &from);
        zox_mixer_render(out, 1024);
        const double ms = zox_tst_mixer_costs_ms(from);
        total += ms;
        slowest = fmax(slowest, ms);
    }
    zox_tst_check(zox_mixer_voices_playing() == zox_tst_mixer_costs_sounds, "[%i] voices were playing", zox_mixer_voices_playing());
    zox_tst_perf("callback_block", total / zox_tst_mixer_costs_blocks, "ms");
    zox_tst_perf("callback_block_slowest", slowest, "ms");
    dispose_mixer();
}

static void zox_tsts_mixer_costs() {
    zox_tst_add("mixer_costs", zox_tst_sound_mixer_ready, zox_tst_mixer_costs_check, 60);
    zox_tst_set_setup("mixer_costs", NULL, 1);
    zox_tst_set_perf("mixer_costs");
}
