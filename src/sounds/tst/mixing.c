// Mixing by hand for tests: no device, each step a frame (sys/mix.c), then the device's callback takes what it would play
//  - zox_tst_mixing_begin: levels at 1, a listener at the origin facing -z; zox_tst_mixing_end puts all back
static entity zox_tst_listener;
static float zox_tst_mixing_old[3];
static byte zox_tst_mixing_was[3];
static double zox_tst_mixing_dt;

// what the device would play next
static inline void zox_tst_stream(float* out, int frames) {
    static float unheard[2 * 4096];
    for (int left = frames; left > 0; left -= 4096) {
        const int count = left < 4096 ? left : 4096;
        zox_mixer_stream(out ? out : unheard, count);
        out = out ? out + 2 * count : NULL;
    }
}

static inline void zox_tst_mix(ecs* world) {
    zox_run(world, zox_id(sound_read_system));
    zox_run(world, zox_id(sound_gain_system));
    zox_run(world, zox_id(mixer_sum_system));
}

static inline int zox_tst_sounds_playing(ecs* world) {
    return zox_count_types(SoundPlaying);
}

static inline void zox_tst_stop_sounds(ecs* world) {
    entity playing[512];
    int count = 0;
    zox_each_begin(SoundPlaying);
        if (count < 512) {
            playing[count++] = e;
        }
    zox_each_end();
    for (int i = 0; i < count; i++) {
        zox_delete(playing[i]);
    }
}

// plays a copy of mono samples after a delay (seconds), from a position (3D) or in the middle (NULL)
static inline entity zox_tst_play(ecs* world, const float* samples, uint length, const float3* position, float delay) {
    SoundData data = { length, soundpool_alloc(length) };
    memcpy(data.value, samples, length * sizeof(float));
    const entity e = zox_ins(world, prefab_sound);
    zox_set_ptr(e, SoundData, data);
    zox_set(e, SoundVolume, { 1 });
    if (position) {
        zox_set(e, SoundPosition, { *position });
    }
    if (delay > 0) {
        zox_set(e, SoundDelay, { delay });
    }
    zox_add(e, Dirty);
    return e;
}

void zox_tst_mixing_begin(ecs* world) {
    zox_tst_mixing_old[0] = master_volume;
    zox_tst_mixing_old[1] = volume_sfx;
    zox_tst_mixing_old[2] = volume_music;
    zox_tst_mixing_was[0] = nosounds;
    zox_tst_mixing_was[1] = audio_enabled;
    zox_tst_mixing_was[2] = sound_underwater;
    zox_tst_mixing_dt = zox_delta_time;
    zox_delta_time = 1 / 60.0;
    master_volume = volume_sfx = volume_music = 1;
    nosounds = 0;
    audio_enabled = 1;
    sound_underwater = 0;
    zox_tst_stop_sounds(world);
    zox_tst_listener = zox_new();
    zox_set(zox_tst_listener, Position3D, { float3_zero });
    zox_set(zox_tst_listener, Rotation3D, { float4_identity });
    zox_add(zox_tst_listener, SoundListener);
    // the levels ease to 1
    for (int i = 0; i < 2; i++) {
        zox_tst_mix(world);
        zox_tst_stream(NULL, mixer_ease_frames);
    }
}

void zox_tst_mixing_end(ecs* world) {
    zox_tst_stop_sounds(world);
    zox_delete(zox_tst_listener);
    master_volume = zox_tst_mixing_old[0];
    volume_sfx = zox_tst_mixing_old[1];
    volume_music = zox_tst_mixing_old[2];
    nosounds = zox_tst_mixing_was[0];
    audio_enabled = zox_tst_mixing_was[1];
    sound_underwater = zox_tst_mixing_was[2];
    zox_delta_time = zox_tst_mixing_dt;
}

// tst: sound_streaming, samples streamed over uneven game frames are the same sounds made in one go, no gap or repeat
//  - tones of different lengths, delays and starts, frames of 0 to 80ms, some passed by the device as they're made
//      (their stretch isn't used); open, then under water (the muffle's state goes on through the frames)
//  - one frame longer than what's ready: it runs dry once, fades out and back in, and goes on from the next sample
//  - a sound starting in a stretch used late (little left to play) eases in, no click
//  - run: bash bsh/tst.sh sound_streaming
#define zox_tst_streaming_frames 44100

static inline float zox_tst_tone(int tone, uint j) {
    return 0.15f * sinf(2 * (float) M_PI * (110 << tone) * j / sound_sample_rate + 0.5f);
}

static void zox_tst_sound_streaming_run(ecs* world, byte underwater) {
    static const int game_frames[] = { 16, 7, 80, 16, 0, 33, 16, 5, 50, 16, 16, 24 };     // ms
    static const float delays[4] = { 0, 0.05f, 0.21f, 0 };
    static float expected[2 * zox_tst_streaming_frames];
    static float out[2 * zox_tst_streaming_frames];
    static float tone[zox_tst_streaming_frames];
    memset(expected, 0, sizeof(expected));
    sound_underwater = underwater;
    volume_sfx = underwater ? 1 / sound_underwater_sfx : 1;
    int done = 0, late = 0, started = 0;
    for (int f = 0; done < zox_tst_streaming_frames; f++) {
        // two tones to start, another every 5 frames
        while (started < 4 && (started < 2 || f == 5 * (started - 1))) {
            const uint length = 3000 + 9000 * started;
            for (uint j = 0; j < length; j++) {
                tone[j] = zox_tst_tone(started, j);
            }
            zox_tst_play(world, tone, length, NULL, delays[started]);
            const uint start = done + (uint) (delays[started] * sound_sample_rate);
            for (uint j = 0; j < length && start + j < zox_tst_streaming_frames; j++) {
                expected[2 * (start + j)] += tone[j];
                expected[2 * (start + j) + 1] += tone[j];
            }
            started++;
        }
        int frames = game_frames[f % 12] * sound_sample_rate / 1000;
        frames = frames < zox_tst_streaming_frames - done ? frames : zox_tst_streaming_frames - done;
        zox_run(world, zox_id(sound_read_system));
        zox_run(world, zox_id(sound_gain_system));
        // the device takes a block before they're summed
        int early = 0;
        if (f % 5 == 4 && frames >= 256) {
            early = 256;
            zox_tst_stream(out + 2 * done, early);
            late++;
        }
        zox_run(world, zox_id(mixer_sum_system));
        zox_tst_stream(out + 2 * (done + early), frames - early);
        done += frames;
    }
    if (underwater) {
        MuffleState filter = { .open = 1, .target = 1 - expf(-2 * M_PI * mixer_muffle_cutoff / sound_sample_rate) };
        static float dry[2 * zox_tst_streaming_frames];
        memcpy(dry, expected, sizeof(dry));
        muffle_filter(&filter, dry, expected, zox_tst_streaming_frames);
    }
    int wrong = 0, first = -1;
    float worst = 0;
    for (int j = 0; j < 2 * zox_tst_streaming_frames; j++) {
        const float off = fabsf(out[j] - mixer_limit(expected[j]));
        worst = fmaxf(worst, off);
        if (off > 0.0001f) {
            first = first < 0 ? j / 2 : first;
            wrong++;
        }
    }
    zox_log("[tst] streamed [%i] samples%s, [%i] stretches passed by the device, at most [%.6f] off", done,
        underwater ? " under water" : "", late, worst);
    zox_tst_check(!wrong, "[%i] of [%i] samples streamed%s differ, the first [%i], by up to [%.4f]", wrong, 2 * done,
        underwater ? " under water" : "", first, worst);
}

static void zox_tst_sound_streaming_dry(ecs* world) {
    static float samples[zox_tst_streaming_frames];
    static float out[2 * (mixer_ahead_frames + 4000)];
    const int slow = mixer_ahead_frames + 2000;     // a frame longer than what's ready
    for (int j = 0; j < zox_tst_streaming_frames; j++) {
        samples[j] = zox_tst_tone(1, j) * 2;
    }
    MixerStream* stream = zox_get(mixer_master, MixerOutput)->value;
    const uint dry = stream->dry;
    zox_tst_play(world, samples, zox_tst_streaming_frames, NULL, 0);
    zox_tst_mix(world);
    zox_tst_stream(out, slow);
    zox_tst_mix(world);
    zox_tst_stream(out + 2 * slow, 2000);
    zox_tst_check(stream->dry == dry + 1, "a frame too slow ran dry [%u] times, not once", stream->dry - dry);
    float jump = 0;
    for (int j = 1; j < slow + 2000; j++) {
        jump = fmaxf(jump, fabsf(out[2 * j] - out[2 * j - 2]));
    }
    zox_tst_check(jump < 0.03f, "running dry clicks, a step of [%.3f]", jump);
    zox_tst_check(out[2 * (slow - 1)] == 0, "it plays [%.3f] while it's dry, not silence", out[2 * (slow - 1)]);
    // the next sample after the last one played, once it has faded in
    int wrong = 0;
    for (int j = 2 * mixer_fade_frames; j < 2000; j++) {
        wrong += fabsf(out[2 * (slow + j)] - samples[mixer_ahead_frames + j]) > 0.0001f;
    }
    zox_tst_check(!wrong, "after running dry [%i] samples aren't the next ones", wrong);
}

// a slow frame's stretch, passed by the device but used with little left: a sound starting in it is heard from its middle
static void zox_tst_sound_streaming_late(ecs* world) {
    static float samples[zox_tst_streaming_frames];
    static float out[2 * 2 * mixer_fade_frames];
    for (int j = 0; j < zox_tst_streaming_frames; j++) {
        samples[j] = 0.5f * sinf(2 * (float) M_PI * 220 * j / sound_sample_rate);
    }
    MixerStream* stream = zox_get(mixer_master, MixerOutput)->value;
    zox_tst_mix(world);
    zox_tst_stream(NULL, mixer_ahead_frames / 2 + 1);
    const uint used = stream->used;
    zox_tst_play(world, samples, zox_tst_streaming_frames, NULL, 0);
    zox_run(world, zox_id(sound_read_system));
    zox_run(world, zox_id(sound_gain_system));
    const int passed = 250;     // near the tone's peak
    zox_tst_stream(NULL, passed);
    zox_run(world, zox_id(mixer_sum_system));
    zox_tst_stream(out, 2 * mixer_fade_frames);
    zox_tst_check(stream->used == used + 1, "the late stretch wasn't used, nothing tested");
    float jump = fabsf(out[0]);
    for (int j = 1; j < 2 * (int) mixer_fade_frames; j++) {
        jump = fmaxf(jump, fabsf(out[2 * j] - out[2 * j - 2]));
    }
    zox_tst_check(jump < 0.03f, "a sound started in a late stretch clicks, a step of [%.3f]", jump);
    int wrong = 0;
    for (int j = mixer_fade_frames; j < 2 * (int) mixer_fade_frames; j++) {
        wrong += fabsf(out[2 * j] - samples[passed + j]) > 0.0001f;
    }
    zox_tst_check(!wrong, "[%i] samples after it eased in aren't the sound's", wrong);
}

static void zox_tst_sound_streaming_check(ecs* world) {
    zox_tst_mixing_begin(world);
    zox_tst_sound_streaming_run(world, 0);
    zox_tst_stop_sounds(world);
    zox_tst_sound_streaming_dry(world);
    zox_tst_stop_sounds(world);
    zox_tst_sound_streaming_late(world);
    zox_tst_stop_sounds(world);
    zox_tst_mix(world);
    zox_tst_stream(NULL, 2000);
    zox_tst_sound_streaming_run(world, 1);
    zox_tst_mixing_end(world);
}

// tst: sound_doppler, a sound follows its source, read faster as it comes closer and slower as it leaves
//  - a still one is read at exactly 1, teleported ones too (far, and a short way in one frame), a sound without a
//      place too, whatever the listener does
//  - run: bash bsh/tst.sh sound_doppler
typedef struct {
    const char* name;
    float3 from;
    float3 step;        // metres a second
    float3 jump;        // on the 5th frame
    int faster;         // 1 read faster, -1 slower, 0 exactly 1
} zox_tst_doppler_case;

static void zox_tst_sound_doppler_check(ecs* world) {
    static const zox_tst_doppler_case cases[] = {
        { "closer", { 0, 0, -20 }, { 0, 0, 10 }, { 0, 0, 0 }, 1 },
        { "leaving", { 0, 0, -10 }, { 0, 0, -10 }, { 0, 0, 0 }, -1 },
        { "still", { 5, 0, -5 }, { 0, 0, 0 }, { 0, 0, 0 }, 0 },
        { "teleported far", { 0, 0, -30 }, { 0, 0, 0 }, { 0, 0, 25 }, 0 },
        { "teleported near", { 0, 0, -10 }, { 0, 0, 0 }, { 0, 0, 2 }, 0 },
    };
    enum { count = sizeof(cases) / sizeof(cases[0]), game_frames = 12, step = 735 };
    static float samples[game_frames * step * 2];
    zox_tst_mixing_begin(world);
    for (int j = 0; j < game_frames * step * 2; j++) {
        samples[j] = 0.01f;
    }
    entity sources[count], sounds[count];
    for (int i = 0; i < count; i++) {
        sources[i] = zox_new();
        zox_set(sources[i], Position3D, { cases[i].from });
        sounds[i] = zox_tst_play(world, samples, game_frames * step * 2, NULL, 0);
        set_sound_source(world, sounds[i], sources[i]);
    }
    const entity ui = zox_tst_play(world, samples, game_frames * step * 2, NULL, 0);
    for (int f = 0; f < game_frames; f++) {
        zox_tst_mix(world);
        zox_tst_stream(NULL, step);
        for (int i = 0; i < count; i++) {
            const float3 moved = float3_scale(cases[i].step, zox_delta_time);
            float3 at = float3_add(zox_getv(sources[i], Position3D), moved);
            if (f == 5) {
                at = float3_add(at, cases[i].jump);
            }
            zox_set(sources[i], Position3D, { at });
        }
    }
    zox_tst_mix(world);
    const double played = game_frames * step;
    for (int i = 0; i < count; i++) {
        const SoundRead* read = zox_get(sounds[i], SoundRead);
        const double speed = read->next.position / played;
        zox_log("[tst] [%s] read at [%.5f]", cases[i].name, speed);
        zox_tst_check(cases[i].faster > 0 ? speed > 1.01 && speed < 1.05 : cases[i].faster < 0 ? speed < 0.99 && speed > 0.95 :
            speed == 1, "a sound [%s] is read at [%.5f]", cases[i].name, speed);
        const float3 at = zox_getv(sounds[i], SoundPosition);
        zox_tst_check(float3_distance(at, zox_getv(sources[i], Position3D)) < 0.0001f, "a sound [%s] left its source",
            cases[i].name);
    }
    // the listener walks: the ui's sound doesn't care, a still source's does
    for (int f = 0; f < 3; f++) {
        zox_set(zox_tst_listener, Position3D, {{ 0, 0, -0.1f * f }});
        zox_tst_mix(world);
        zox_tst_stream(NULL, step);
    }
    zox_tst_mix(world);
    zox_tst_check(zox_get(ui, SoundRead)->next.position == played + 3 * step, "a ui sound is read at another speed than 1");
    zox_tst_check(zox_get(sounds[2], SoundRead)->next.position > played + 3 * step, "the listener coming closer isn't heard");
    for (int i = 0; i < count; i++) {
        zox_delete(sources[i]);
    }
    zox_tst_mixing_end(world);
}


// tst: sound_pause, a playing sound held where it is (SoundPaused) and let go on
//  - a second's tone, paused after a quarter of it for half a second, then to its end
//  - paused: silent once eased, still there; let go: it plays all the rest of it, no step louder than the tone's own
//  - run: bash bsh/tst.sh sound_pause
#define zox_tst_pause_frame 735     // a 60th of a second

void zox_tst_sound_pause_check(ecs* world) {
    static float tone[sound_sample_rate], out[2 * 3 * sound_sample_rate];
    float own = 0;
    for (uint j = 0; j < sound_sample_rate; j++) {
        tone[j] = 0.5f * sinf(2 * (float) M_PI * 220 * j / sound_sample_rate);
        own = j ? fmaxf(own, fabsf(tone[j] - tone[j - 1])) : 0;
    }
    zox_tst_mixing_begin(world);
    const entity e = zox_tst_play(world, tone, sound_sample_rate, NULL, 0);
    const int paused = 15, on = 45, frames = 3 * sound_sample_rate / zox_tst_pause_frame;
    byte held = 0;
    double before = 0, after = 0;
    for (int f = 0; f < frames; f++) {
        if (f == paused) {
            zox_add(e, SoundPaused);
        } else if (f == on) {
            held = zox_valid(e) && zox_has(e, SoundPlaying);
            after = held ? zox_get(e, SoundRead)->next.position : 0;
            zox_remove(e, SoundPaused);
        } else if (f == on - 10) {
            before = zox_valid(e) ? zox_get(e, SoundRead)->next.position : -1;
        }
        zox_tst_mix(world);
        zox_tst_stream(out + 2 * f * zox_tst_pause_frame, zox_tst_pause_frame);
    }
    float still = 0, step = 0;
    int last = 0;
    for (int j = 1; j < frames * zox_tst_pause_frame; j++) {
        const float value = fabsf(out[2 * j]);
        step = fmaxf(step, fabsf(out[2 * j] - out[2 * j - 2]));
        if (j > paused * zox_tst_pause_frame + 2 * mixer_ease_frames && j < on * zox_tst_pause_frame) {
            still = fmaxf(still, value);
        }
        last = value > 0.01f ? j : last;
    }
    const float played = (last - (on - paused) * zox_tst_pause_frame) / (float) sound_sample_rate;
    zox_log("[tst] held at sample [%.0f], loudest there [%g], [%.3f]s played in all, steps to [%.4f] of the tone's [%.4f]",
        after, still, played, step, own);
    zox_tst_check(held && before == after && after > 0, "paused, it went from sample [%.0f] to [%.0f]", before, after);
    zox_tst_check(still == 0, "paused, it's heard at [%g]", still);
    zox_tst_check(fabsf(played - 1) < 0.05f, "[%.3f]s of its second played", played);
    zox_tst_check(step < own * 1.1f, "a step of [%.4f], the tone's own are [%.4f]", step, own);
    zox_tst_check(!zox_valid(e), "it's still there once it's played");
    zox_tst_mixing_end(world);
}
static void zox_tsts_mixing() {
    zox_tst_add("sound_streaming", zox_tst_sound_mixer_ready, zox_tst_sound_streaming_check, 30);
    zox_tst_set_setup("sound_streaming", NULL, 1);
    zox_tst_add("sound_doppler", zox_tst_sound_mixer_ready, zox_tst_sound_doppler_check, 30);
    zox_tst_set_setup("sound_doppler", NULL, 1);
    zox_tst_add("sound_pause", zox_tst_sound_mixer_ready, zox_tst_sound_pause_check, 30);
    zox_tst_set_setup("sound_pause", NULL, 1);
}
