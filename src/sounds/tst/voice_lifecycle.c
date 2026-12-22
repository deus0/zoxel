// tst: sound_voice_lifecycle, playing sounds go on across blocks, and the one closest to finishing makes way.
static void zox_tst_sound_voice_lifecycle_check(ecs* world) {
    zox_tst_mixing_begin(world);
    master_volume = 0.5f;
    for (int i = 0; i < 2; i++) {
        zox_tst_mix(world);
        zox_tst_stream(NULL, mixer_ease_frames);
    }
    const float first[] = { 0.125f, 0.25f, 0.375f, 0.5f };
    const float second[] = { -0.25f, 0.125f };
    zox_tst_play(world, first, 4, NULL, 0);
    zox_tst_play(world, second, 2, NULL, 2.25f / sound_sample_rate);
    const float expected[] = { 0.0625f, 0.125f, 0.0625f, 0.3125f, 0, 0 };
    float output[6];
    for (int block = 0; block < 2; block++) {
        zox_tst_mix(world);
        zox_mixer_stream(output, 3);
        for (int frame = 0; frame < 3; frame++) {
            const float value = expected[3 * block + frame];
            zox_tst_check(output[2 * frame] == value && output[2 * frame + 1] == value,
                "mixed frame [%i] was [%.4f, %.4f], expected [%.4f] on both channels",
                3 * block + frame, output[2 * frame], output[2 * frame + 1], value);
        }
    }
    zox_tst_mix(world);
    zox_tst_check(!zox_tst_sounds_playing(world), "[%i] sounds still play after their last sample", zox_tst_sounds_playing(world));

    master_volume = 1;
    zox_tst_mix(world);
    zox_tst_stream(NULL, mixer_ease_frames);
    const float quiet[] = { 0.005f, 0.005f, 0.005f, 0.005f };
    const float replacement = -0.125f;
    entity shortest = 0;
    for (int i = 0; i < mixer_sounds_max; i++) {
        const entity e = zox_tst_play(world, quiet, i == 5 || i == 7 ? 2 : 4, NULL, i == 5 ? 4.25f / sound_sample_rate : 0);
        shortest = i == 7 ? e : shortest;
    }
    zox_tst_mix(world);
    zox_mixer_stream(output, 1);
    zox_tst_check(zox_tst_sounds_playing(world) == mixer_sounds_max, "the fixture did not fill the mixer");
    // the shorter one to come isn't the one to go, it has only just started
    const entity replacing = zox_tst_play(world, &replacement, 1, NULL, 0);
    zox_tst_mix(world);
    zox_tst_check(!zox_alive(shortest) && zox_alive(replacing) && zox_tst_sounds_playing(world) == mixer_sounds_max,
        "the sound closest to finishing didn't make way for a new one, [%i] playing", zox_tst_sounds_playing(world));
    zox_mixer_stream(output, 1);
    const float expected_after_eviction = (mixer_sounds_max - 2) * quiet[0] + replacement;
    zox_tst_check(fabsf(output[0] - expected_after_eviction) < 1e-5f && fabsf(output[1] - expected_after_eviction) < 1e-5f,
        "after one made way it plays [%.4f], not [%.4f]: the evicted one's or a delayed one early", output[0],
        expected_after_eviction);
    zox_tst_mixing_end(world);
}
