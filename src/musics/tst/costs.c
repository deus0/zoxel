// tst: sound_costs, what generated sounds cost as they play (doc/stats/sounds.md), logged, never asserted
//  - songs: the realm's two (seeds 666 and 4242) and a menu theme, each note timed as the music system generates it,
//      notes starting in one frame (1/60s) add up: its slowest frame, its slowest note, the whole song
//  - jingles: every note spawns in one frame (spawn_jingle), the whole jingle is that frame
//  - instruments: each generating a second of A3 (220hz)
//  - effects: each sound_effects row at its longest
//  - each twice: by the instruments' functions, then made from instrument entities' base sounds ("base_"), copied whole
//      as before notes were read as they play (by its function when the base is too short: counted as fallbacks)
//  - a note's cost split into resampling and shaping, and the notes a realm's instruments would keep (one a frequency)
//  - songs as they play now, 60 frames a second: each note read from its base sound a stretch a frame (mix/note.c),
//      against copied whole as it starts, then the copy read a stretch a frame
//  - run: bash bsh/tst.sh sound_costs (--release for release numbers)
static entity zox_tst_costs_instruments;
static int zox_tst_costs_fallbacks;

// ms to generate a note, from its instrument in holder (0: by its function)
static inline double zox_tst_cost_ms(ecs* world, entity holder, byte instrument, float frequency, float seconds,
    float volume, float* samples)
{
    struct timespec t0, t1;
    const uint length = (uint) (seconds * sound_sample_rate);
    clock_gettime(CLOCK_MONOTONIC, &t0);
    const SoundData* base = holder ? instrument_base_sound(world, find_instrument(world, holder, instrument)) : 0;
    if (!base || !zox_tst_note_samples(instrument, base->value, base->length, frequency, seconds, volume, 0,
        samples, length)) {
        zox_tst_costs_fallbacks += holder && instrument_has_base(instrument);
        generate_instrument_samples(instrument, frequency, seconds, volume, 0, samples, length);
    }
    clock_gettime(CLOCK_MONOTONIC, &t1);
    return (t1.tv_sec - t0.tv_sec) * 1000.0 + (t1.tv_nsec - t0.tv_nsec) / 1000000.0;
}

// a perf name: its kind, prefixed, its spaces underscores
static inline void zox_tst_cost_name(char* what, uint size, const char* prefix, const char* kind, const char* name) {
    snprintf(what, size, "%s%s_%s", prefix, kind, name);
    for (char* c = what; *c; c++) {
        *c = *c == ' ' ? '_' : *c;
    }
}

static inline void zox_tst_cost_song(ecs* world, entity holder, const char* prefix, const char* name, const Song* song,
    float* samples)
{
    double slowest_frame = 0, slowest_note = 0, total = 0, frame_ms = 0;
    int frame = -1;
    for (uint i = 0; i < song->events_count; i++) {
        const SongEvent event = song->events[i];
        const double ms = zox_tst_cost_ms(world, holder, event.instrument, note_frequencies[event.note],
            fminf(event.seconds, MAX_SOUND_DATA / sample_rate_f), event.volume, samples);
        const int at = (int) (event.start * 60);
        if (at != frame) {
            frame = at;
            frame_ms = 0;
        }
        frame_ms += ms;
        slowest_frame = fmax(slowest_frame, frame_ms);
        slowest_note = fmax(slowest_note, ms);
        total += ms;
    }
    char what[64];
    zox_tst_cost_name(what, sizeof(what), prefix, name, "slowest_frame");
    zox_tst_perf(what, slowest_frame, "ms");
    zox_tst_cost_name(what, sizeof(what), prefix, name, "slowest_note");
    zox_tst_perf(what, slowest_note, "ms");
    zox_tst_cost_name(what, sizeof(what), prefix, name, "total");
    zox_tst_perf(what, total, "ms");
    zox_log("[tst] [%s] [%u] notes over [%.0fs]", name, song->events_count, song->seconds);
}

static inline void zox_tst_costs(ecs* world, entity holder, const char* prefix, float* samples) {
    char what[64];
    zox_tst_costs_fallbacks = 0;
    for (byte instrument = instrument_none + 1; instrument < instrument_end; instrument++) {
        zox_tst_cost_name(what, sizeof(what), prefix, "second", instruments[instrument].name);
        zox_tst_perf(what, zox_tst_cost_ms(world, holder, instrument, 220, 1, 1, samples), "ms");
    }
    static Song song;
    compose_song(666, instrument_soft_piano, 0, 0, &song);
    zox_tst_cost_song(world, holder, prefix, "realm_song", &song, samples);
    compose_song(4242, instrument_flute, 0, 0, &song);
    zox_tst_cost_song(world, holder, prefix, "town_song", &song, samples);
    compose_menu_theme(1, &song);
    zox_tst_cost_song(world, holder, prefix, "menu_theme", &song, samples);
    for (int t = 0; t < jingle_end; t++) {
        JingleNote notes[jingle_max_notes * 2];
        const int count = jingle_performed(t, notes, jingle_max_notes * 2);
        double ms = 0;
        for (int i = 0; i < count; i++) {
            const int index = jingles[t].tonic + notes[i].note;
            if (index > 0 && index < notes_max) {
                ms += zox_tst_cost_ms(world, holder, notes[i].instrument, note_frequencies[index],
                    fminf(notes[i].seconds, 2.8f), notes[i].volume, samples);
            }
        }
        zox_tst_cost_name(what, sizeof(what), prefix, "jingle", jingles[t].name);
        zox_tst_perf(what, ms, "ms");
    }
    for (int i = 0; i < sound_effect_end; i++) {
        const SoundEffect* effect = &sound_effects[i];
        zox_tst_cost_name(what, sizeof(what), prefix, "effect", effect->name);
        zox_tst_perf(what, zox_tst_cost_ms(world, holder, effect->instrument, note_frequencies[effect->note_max],
            effect->seconds_max, effect->volume_max, samples), "ms");
    }
    if (holder) {
        zox_log("[tst] [%i] notes too far from their base sound, by their function", zox_tst_costs_fallbacks);
        // the base sounds, generated once a realm (instrument_generate_system, a few ms a frame)
        double total = 0, slowest = 0;
        uint samples_total = 0;
        for (byte instrument = instrument_none + 1; instrument < instrument_end; instrument++) {
            if (!instrument_has_base(instrument)) {
                continue;
            }
            const uint length = instrument_base_length(instrument);
            float* base = malloc(length * sizeof(float));
            struct timespec t0, t1;
            clock_gettime(CLOCK_MONOTONIC, &t0);
            for (byte take = 0; take < instrument_takes(instrument); take++) {
                instrument_base_samples(instrument, instrument_take_frequency(instrument, take), base, length);
            }
            clock_gettime(CLOCK_MONOTONIC, &t1);
            free(base);
            const double ms = (t1.tv_sec - t0.tv_sec) * 1000.0 + (t1.tv_nsec - t0.tv_nsec) / 1000000.0;
            total += ms;
            slowest = fmax(slowest, ms / instrument_takes(instrument));
            samples_total += length * instrument_takes(instrument);
        }
        // the organ's, by its function and by its graph
        const uint length = instrument_base_length(instrument_organ);
        const float frequency = instrument_base_frequency(instrument_organ);
        double t = get_time_ms();
        instrument_base_samples(instrument_organ, frequency, samples, length);
        zox_tst_perf("base_organ_function", get_time_ms() - t, "ms");
        t = get_time_ms();
        sound_graph_samples(world, sound_graph_organ, frequency, samples, length);
        zox_tst_perf("base_organ_graph", get_time_ms() - t, "ms");
        zox_tst_perf("base_sounds_slowest", slowest, "ms");
        zox_tst_perf("base_sounds_total", total, "ms");
        zox_tst_perf("base_sounds_memory", samples_total * sizeof(float) / (1024.0 * 1024.0), "mb");
    }
}

// a note made from holder's base sounds: ms resampling and ms shaping them
static inline void zox_tst_cost_split(ecs* world, entity holder, byte instrument, float frequency, float seconds,
    float volume, float* samples, double* resampling, double* shaping)
{
    const uint length = (uint) (seconds * sound_sample_rate);
    const SoundData* base = instrument_base_sound(world, find_instrument(world, holder, instrument));
    const double start = get_time_ms();
    if (!base || !zox_tst_resample(instrument, base->value, base->length, frequency, samples, length)) {
        return;
    }
    const double resampled = get_time_ms();
    instrument_shape_samples(&instruments[instrument], seconds, volume, 0, samples, length);
    *resampling += resampled - start;
    *shaping += get_time_ms() - resampled;
}

static inline void zox_tst_cost_split_log(const char* name, double resampling, double shaping) {
    char what[64];
    zox_tst_cost_name(what, sizeof(what), "", "resampling", name);
    zox_tst_perf(what, resampling, "ms");
    zox_tst_cost_name(what, sizeof(what), "", "shaping", name);
    zox_tst_perf(what, shaping, "ms");
}

// the notes an instrument would keep, one a frequency: how many, their memory (a steady one's 8 cycles looped, a whole
//  note as long as the longest asked for)
static inline void zox_tst_cost_kept(const char* name, const zox_tst_played_notes* played) {
    int pairs = 0;
    double samples = 0;
    for (byte type = instrument_none + 1; type < instrument_end; type++) {
        for (int note = 1; note < notes_max; note++) {
            const float seconds = played->seconds[type][note];
            pairs += seconds > 0;
            samples += seconds <= 0 ? 0 : instruments[type].steady ?
                instrument_period_cycles * sample_rate_f / note_frequencies[note] : seconds * sample_rate_f;
        }
    }
    char what[64];
    zox_tst_cost_name(what, sizeof(what), "", "kept_notes", name);
    zox_tst_perf(what, pairs, "notes");
    zox_tst_cost_name(what, sizeof(what), "", "kept_memory", name);
    zox_tst_perf(what, samples * sizeof(float) / (1024.0 * 1024.0), "mb");
}

typedef struct {
    double total;
    double slowest;     // frame
    double start;       // slowest one starting a note
} zox_tst_playing_cost;

// a song's notes in play, one a time: ms over the song, its slowest frame (notes in one frame add up)
static inline zox_tst_playing_cost zox_tst_cost_playing(ecs* world, entity holder, const Song* song, byte copied, float* samples) {
    static double frames[60 * 60 * 10];
    static float stretch[mixer_ahead_frames];
    const int frames_max = sizeof(frames) / sizeof(frames[0]);
    memset(frames, 0, sizeof(frames));
    zox_tst_playing_cost cost = { 0 };
    for (uint i = 0; i < song->events_count; i++) {
        const SongEvent event = song->events[i];
        const float seconds = fminf(event.seconds, MAX_SOUND_DATA / sample_rate_f);
        const uint length = (uint) (seconds * sound_sample_rate);
        const entity base = instrument_base_entity(world, find_instrument(world, holder, event.instrument));
        const SoundData* data = base ? zox_get(base, SoundData) : NULL;
        const InstrumentData* instrument = &instruments[event.instrument];
        SoundNote note;
        if (!data || !sound_note_of(event.instrument, data->length, note_frequencies[event.note], length, &note)) {
            continue;
        }
        const int from = (int) (event.start * 60);
        double start = get_time_ms();
        if (copied) {
            zox_tst_note_samples(event.instrument, data->value, data->length, note_frequencies[event.note], seconds,
                event.volume, 0, samples, length);
        } else {
            const volatile float peak = sound_note_peak(instrument, &note, seconds, zox_get(base, SoundPeaks), data->value, data->length);
            (void) peak;
        }
        double ms = get_time_ms() - start;
        cost.start = fmax(cost.start, ms);
        for (uint f = 0; f * 735 < length; f++) {
            const SoundCursor cursor = { .position = f * 735, .speed = { 1, 1 } };
            start = get_time_ms();
            if (copied) {
                sound_read(samples, length, &cursor, stretch);
            } else {
                sound_note_read(instrument, &note, seconds, data->value, data->length, &cursor, stretch);
            }
            ms += get_time_ms() - start;
            if (from + (int) f < frames_max) {
                frames[from + f] += ms;
            }
            cost.total += ms;
            ms = 0;
        }
    }
    for (int f = 0; f < frames_max; f++) {
        cost.slowest = fmax(cost.slowest, frames[f]);
    }
    return cost;
}

// what an instrument keeping its notes would save and hold (doc/plans/sounds.md step 4)
static inline void zox_tst_costs_notes(ecs* world, entity holder, float* samples) {
    static zox_tst_played_notes songs, effects, all;
    static Song song;
    double resampling = 0, shaping = 0;
    for (int s = 0; s < 2; s++) {
        compose_song(s ? 4242 : 666, s ? instrument_flute : instrument_soft_piano, 0, 0, &song);
        for (uint i = 0; i < song.events_count; i++) {
            const SongEvent event = song.events[i];
            zox_tst_play_note(&songs, event.instrument, event.note, event.seconds);
            zox_tst_play_note(&all, event.instrument, event.note, event.seconds);
            zox_tst_cost_split(world, holder, event.instrument, note_frequencies[event.note],
                fminf(event.seconds, MAX_SOUND_DATA / sample_rate_f), event.volume, samples, &resampling, &shaping);
        }
    }
    zox_tst_cost_split_log("songs", resampling, shaping);
    for (int copied = 1; copied >= 0; copied--) {
        zox_tst_playing_cost cost = { 0 };
        double seconds = 0;
        for (int s = 0; s < 2; s++) {
            compose_song(s ? 4242 : 666, s ? instrument_flute : instrument_soft_piano, 0, 0, &song);
            const zox_tst_playing_cost one = zox_tst_cost_playing(world, holder, &song, copied, samples);
            cost.total += one.total;
            cost.slowest = fmax(cost.slowest, one.slowest);
            cost.start = fmax(cost.start, one.start);
            seconds += song.seconds;
        }
        const char* prefix = copied ? "copied_" : "read_";
        char what[64];
        zox_tst_cost_name(what, sizeof(what), prefix, "songs", "total");
        zox_tst_perf(what, cost.total, "ms");
        zox_tst_cost_name(what, sizeof(what), prefix, "songs", "a_frame");
        zox_tst_perf(what, cost.total / (seconds * 60), "ms");
        zox_tst_cost_name(what, sizeof(what), prefix, "songs", "slowest_frame");
        zox_tst_perf(what, cost.slowest, "ms");
        zox_tst_cost_name(what, sizeof(what), prefix, "songs", "slowest_start");
        zox_tst_perf(what, cost.start, "ms");
    }
    zox_tst_play_effects(&effects, 0);
    zox_tst_play_effects(&all, 0);
    resampling = shaping = 0;
    for (byte type = instrument_none + 1; type < instrument_end; type++) {
        for (int note = 1; note < notes_max; note++) {
            if (effects.seconds[type][note] > 0) {
                zox_tst_cost_split(world, holder, type, note_frequencies[note], effects.seconds[type][note], 1, samples,
                    &resampling, &shaping);
            }
        }
    }
    zox_tst_cost_split_log("effects", resampling, shaping);
    resampling = shaping = 0;
    zox_tst_cost_split(world, holder, instrument_piano, 220, 1, 1, samples, &resampling, &shaping);
    zox_tst_cost_split_log("piano_second", resampling, shaping);
    resampling = shaping = 0;
    zox_tst_cost_split(world, holder, instrument_soft_piano, 220, 1, 1, samples, &resampling, &shaping);
    zox_tst_cost_split_log("soft_piano_second", resampling, shaping);
    zox_tst_cost_kept("songs", &songs);
    zox_tst_cost_kept("effects", &effects);
    zox_tst_cost_kept("realm", &all);
}

byte zox_tst_sound_costs_ready(ecs* world) {
    if (!zox_tst_costs_instruments) {
        zox_tst_costs_instruments = spawn_instruments(world, 0);
        return 0;
    }
    return zox_tst_instruments_generated(world, zox_tst_costs_instruments);
}

void zox_tst_sound_costs_check(ecs* world) {
    float* samples = malloc(MAX_SOUND_DATA * sizeof(float));
    zox_tst_costs(world, 0, "", samples);
    zox_tst_costs(world, zox_tst_costs_instruments, "base_", samples);
    zox_tst_costs_notes(world, zox_tst_costs_instruments, samples);
    free(samples);
}
