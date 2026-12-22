// tst: sound_levels, each volume is multiplied in once, and one changed is heard by the sounds already playing
//  - an effect loud enough to hit its instrument's limit, a quiet one and a song's note, half faded, play as they did
//      when their levels were multiplied in as they spawned (generate_instrument_samples at that volume)
//  - the sfx, music and master volumes and a song's fade changed as a sound plays, each alone: it eases to it, no click
//  - run: bash bsh/tst.sh sound_levels
#define zox_tst_levels_max 44100
static float zox_tst_levels_out[2 * zox_tst_levels_max];

static inline void zox_tst_levels_play(ecs* world, uint length) {
    for (uint done = 0; done < length; done += 700) {
        zox_tst_mix(world);
        zox_tst_stream(zox_tst_levels_out + 2 * done, length - done < 700 ? length - done : 700);
    }
}

// the sounds just spawned generated and played, against the old note
static void zox_tst_levels_same(ecs* world, const char* name, byte instrument, float frequency, float seconds, float volume) {
    static float old[zox_tst_levels_max];
    const uint length = (uint) (seconds * sound_sample_rate);
    zox_run(world, zox_id(sound_generate_system));
    zox_tst_check(zox_tst_sounds_playing(world) == 1, "[%s] [%i] sounds play, not 1", name, zox_tst_sounds_playing(world));
    zox_tst_levels_play(world, length);
    generate_instrument_samples(instrument, frequency, seconds, volume, 0, old, length);
    float worst = 0;
    for (uint j = 0; j < length; j++) {
        worst = fmaxf(worst, fabsf(zox_tst_levels_out[2 * j] - mixer_limit(old[j])));
    }
    zox_log("[tst] [%s] plays at a level of [%.4f], it was [%.4f]", name, zox_tst_rms(zox_tst_levels_out, 2 * length),
        zox_tst_rms(old, length));
    zox_tst_check(worst < 0.001f, "[%s] isn't as it was, up to [%.4f] off", name, worst);
    zox_tst_stop_sounds(world);
}

// how loud a constant sound is once eased, and its largest step on the way
static float zox_tst_levels_now(ecs* world, const char* name) {
    static float before = 0;
    zox_tst_levels_play(world, 2100);
    float step = 0;
    for (int j = 0; j < 2100; j++) {
        const float value = zox_tst_levels_out[2 * j];
        step = before ? fmaxf(step, fabsf(value - before)) : step;
        before = value;
    }
    zox_tst_check(step < 0.001f, "[%s] changed clicks, a step of [%.4f]", name, step);
    return before;
}

static void zox_tst_sound_levels_check(ecs* world) {
    zox_tst_mixing_begin(world);
    const entity instruments_were = sound_instruments;
    sound_instruments = 0;
    master_volume = 0.5f;
    volume_sfx = 0.9f;
    volume_music = 0.3f;
    zox_tst_levels_play(world, 2100);
    // as they were
    spawn_sound_generated(world, prefab_sound_generated, instrument_piano, 220, 0.3f, 3);
    zox_tst_levels_same(world, "a loud effect", instrument_piano, 220, 0.3f, 3 * 0.45f);
    spawn_sound_generated(world, prefab_sound_generated, instrument_knock, 440, 0.12f, 3.1f);
    zox_tst_levels_same(world, "a knock", instrument_knock, 440, 0.12f, 3.1f * 0.45f);
    spawn_sound_generated(world, prefab_sound_generated, instrument_edm, 300, 0.3f, 0.6f);
    zox_tst_levels_same(world, "a quiet effect", instrument_edm, 300, 0.3f, 0.6f * 0.45f);
    const entity music = zox_new();
    zox_set(music, MusicVolume, { 0.5f });
    const entity note = spawn_note(world, prefab_note, music, 40, instrument_harp, 0, 0.8f, 0.7f);
    play_music_note(world, music, note, 0.5f);
    zox_tst_levels_same(world, "a note", instrument_harp, note_frequencies[40], 0.8f, 0.7f * 0.15f * 0.5f);
    // changed as they play: an effect, then a note of the song
    static float samples[zox_tst_levels_max];
    for (int j = 0; j < zox_tst_levels_max; j++) {
        samples[j] = 0.4f;
    }
    zox_tst_play(world, samples, zox_tst_levels_max, NULL, 0);
    float level = zox_tst_levels_now(world, "nothing");
    zox_tst_check(fabsf(level - 0.4f * 0.45f) < 0.0001f, "an effect plays at [%.4f]", level);
    volume_sfx = 0.3f;
    level = zox_tst_levels_now(world, "sfx");
    zox_tst_check(fabsf(level - 0.4f * 0.15f) < 0.0001f, "with the sfx volume down it plays at [%.4f]", level);
    volume_music = 0.8f;
    level = zox_tst_levels_now(world, "music");
    zox_tst_check(fabsf(level - 0.4f * 0.15f) < 0.0001f, "the music volume changed an effect to [%.4f]", level);
    master_volume = 1;
    level = zox_tst_levels_now(world, "master");
    zox_tst_check(fabsf(level - 0.4f * 0.3f) < 0.0001f, "with the master volume up it plays at [%.4f]", level);
    volume_sfx = 0;     // off: a note's alone
    zox_tst_levels_now(world, "sfx");
    zox_tst_stop_sounds(world);
    const entity playing = zox_tst_play(world, samples, zox_tst_levels_max, NULL, 0);
    zox_set_link(world, playing, MixerLink, mixer_music);
    zox_set(playing, SoundFade, { 0 });
    zox_add(playing, MusicSound);
    zox_set_link(world, playing, MusicSoundLink, music);
    zox_tst_levels_now(world, "nothing");
    zox_run(world, zox_id(music_sound_fade_system));
    level = zox_tst_levels_now(world, "fade");
    zox_tst_check(fabsf(level - 0.4f * 0.8f * 0.5f) < 0.0001f, "a half faded song's sound plays at [%.4f]", level);
    volume_music = 0.4f;
    level = zox_tst_levels_now(world, "music");
    zox_tst_check(fabsf(level - 0.4f * 0.4f * 0.5f) < 0.0001f, "with the music volume down it plays at [%.4f]", level);
    zox_delete(music);
    sound_instruments = instruments_were;
    zox_tst_mixing_end(world);
}

static void zox_tsts_sound_levels() {
    zox_tst_add("sound_levels", zox_tst_sound_mixer_ready, zox_tst_sound_levels_check, 30);
    zox_tst_set_setup("sound_levels", NULL, 1);
}
