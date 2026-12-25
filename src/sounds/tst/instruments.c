// tst: instrument_notes, notes made from instrument entities' base sounds sound as the old generated ones
//  - spawns the instruments (spawn_instruments), waits for every base sound
//  - each note the jingles, effects and hit sounds play, as long as they play it: made from the base sound
//      (mix/note.c) against the same note by its function (generate_instrument_samples):
//      - the pitched ones at their pitch, within 2% of the old note's (autocorrelation)
//      - its level (rms) within a quarter of the old note's, the choir's within a half
//  - music's notes: tst music_instruments
//  - a generated sound spawned with the instruments playing links its instrument and is made from it
//  - run: bash bsh/tst.sh instrument_notes
#define zox_tst_level_tolerance 0.25
// the choir's vowel (formants at fixed pitches) moves with a resampled note, its loudness with it (2026-12-22)
#define zox_tst_level_tolerance_choir 0.5
static entity zox_tst_instruments;
static entity zox_tst_instrument_sound;
static int zox_tst_instrument_frames;

// how notes were made before they were read as they play (mix/note.c), to compare and time them
// the instrument's base sound (instrument_base_samples) resampled to a frequency, raw: a steady one's period looped, a
//  struck one's decay kept; 0 if a whole note's base is too short for it
byte zox_tst_resample(
    byte instrument,
    const float* base,
    uint base_length,
    float frequency,
    float* samples,
    uint length)
{
    if (!instrument_has_base(instrument) || !base || base_length < 2 || !samples || !length) {
        return 0;
    }
    const InstrumentData* data = &instruments[instrument];
    const double step = frequency / instrument_base_frequency(instrument);
    if (data->steady) {
        double position = 0;
        for (uint j = 0; j < length; j++) {
            const uint i = (uint) position;
            const float t = (float) (position - i);
            const float a = base[i];
            const float b = base[i + 1 < base_length ? i + 1 : 0];
            samples[j] = a + (b - a) * t;
            position += step;
            if (position >= base_length) {
                position -= base_length;
            }
        }
    } else {
        if ((length - 1) * step + 1 >= base_length) {
            return 0;
        }
        const double keep = exp(data->base_decay * (step - 1) / sound_sample_rate);
        double level = 1;
        for (uint j = 0; j < length; j++) {
            const double position = j * step;
            const uint i = (uint) position;
            const float t = (float) (position - i);
            samples[j] = (float) level * (base[i] + (base[i + 1] - base[i]) * t);
            level *= keep;
        }
    }
    return 1;
}

// a note from the instrument's base sound, resampled then shaped as a generated note is; 0 if its base is too short
byte zox_tst_note_samples(
    byte instrument,
    const float* base,
    uint base_length,
    float frequency,
    float seconds,
    float volume,
    float noise,
    float* samples,
    uint length)
{
    if (seconds <= 0 || !zox_tst_resample(instrument, base, base_length, frequency, samples, length)) {
        return 0;
    }
    instrument_shape_samples(&instruments[instrument], seconds, volume, noise, samples, length);
    return 1;
}

static inline double zox_tst_rms(const float* samples, uint length) {
    double sum = 0;
    for (uint j = 0; j < length; j++) {
        sum += samples[j] * samples[j];
    }
    return length ? sqrt(sum / length) : 0;
}

// every note asked of the instruments, the longest it's played, 0 for none
typedef struct {
    float seconds[instrument_end][notes_max];
} zox_tst_played_notes;

static inline void zox_tst_play_note(zox_tst_played_notes* played, byte type, int note, float seconds) {
    if (note > 0 && note < notes_max) {
        played->seconds[type][note] = fmaxf(played->seconds[type][note], fminf(seconds, MAX_SOUND_DATA / sample_rate_f));
    }
}

static inline void zox_tst_play_effect(zox_tst_played_notes* played, const SoundEffect* effect, int nudge) {
    for (int note = effect->note_min - nudge; note <= effect->note_max + nudge; note++) {
        zox_tst_play_note(played, effect->instrument, note, effect->seconds_max * (nudge ? 1.1f : 1));
    }
}

// every note the jingles, effects and hit sounds may play, hit sounds nudged up to nudge notes either way
void zox_tst_play_effects(zox_tst_played_notes* played, int nudge) {
    for (int t = 0; t < jingle_end; t++) {
        for (int i = 0; i < jingles[t].count; i++) {
            const JingleNote note = jingles[t].notes[i];
            zox_tst_play_note(played, note.instrument, jingles[t].tonic + note.note, note.seconds);
        }
    }
    for (int i = 0; i < sound_effect_end; i++) {
        zox_tst_play_effect(played, &sound_effects[i], 0);
    }
    for (int i = 0; i < hit_sounds_count; i++) {
        zox_tst_play_effect(played, hit_sounds[i], nudge);
        // blocks are walked on too, bodies aren't
        if (hit_sounds[i] != &hit_sound_flesh && hit_sounds[i] != &hit_sound_slime && hit_sounds[i] != &hit_sound_ghost) {
            const SoundEffect step = footstep_effect(*hit_sounds[i]);
            zox_tst_play_effect(played, &step, nudge);
        }
    }
    for (int note = coin_clink.note_min; note < notes_max; note += 4) {
        zox_tst_play_note(played, coin_clink.instrument, note, coin_clink.seconds_max);
    }
    zox_tst_play_effect(played, &break_sound_wood, nudge);
    zox_tst_play_effect(played, &break_sound_clay, nudge);
    // items' eating and drinking
    const SoundEffect gulp = { "gulp", instrument_gulp, 38, 42, 0.22f, 0.26f, 1.6f, 1.8f };
    zox_tst_play_effect(played, &gulp, 0);
}

// a whole note as it plays: its stretches one after the other, at its instrument's gain
byte zox_tst_note_played(ecs* world, entity base, byte type, float frequency, float seconds, float volume, float* samples,
    uint length)
{
    SoundNote note;
    const SoundData* data = base ? zox_get(base, SoundData) : NULL;
    if (!data || !sound_note_of(type, data->length, frequency, length, &note)) {
        return 0;
    }
    const float gain = instrument_gain(&instruments[type], volume,
        sound_note_peak(&instruments[type], &note, seconds, zox_get(base, SoundPeaks), data->value, data->length));
    static float stretch[mixer_ahead_frames];
    for (uint from = 0; from < length; from += mixer_ahead_frames) {
        const SoundCursor cursor = { .position = from, .speed = { 1, 1 } };
        sound_note_read(&instruments[type], &note, seconds, data->value, data->length, &cursor, stretch);
        for (uint j = 0; j < mixer_ahead_frames && from + j < length; j++) {
            samples[from + j] = clampf(stretch[j] * gain, -1, 1);
        }
    }
    return 1;
}

// each played note made from its instrument's base sound against the same note by its function: pitch and level (rms)
void zox_tst_compare_notes(ecs* world, entity holder, const zox_tst_played_notes* played) {
    float* old = malloc(MAX_SOUND_DATA * sizeof(float));
    float* made = malloc(MAX_SOUND_DATA * sizeof(float));
    float* copied = malloc(MAX_SOUND_DATA * sizeof(float));
    int compared = 0;
    for (byte type = instrument_none + 1; type < instrument_end; type++) {
        if (!instrument_has_base(type)) {
            continue;
        }
        const char* name = instruments[type].name;
        const entity base = instrument_base_entity(world, find_instrument(world, holder, type));
        zox_tst_check(base, "[%s] has no base sound", name);
        int first = 0, last = 0;
        double quietest = 1e6, loudest = 0;
        double copied_worst = 1;
        float longest = 0;
        for (int note = 1; base && note < notes_max; note++) {
            const float seconds = played->seconds[type][note];
            if (seconds <= 0 || (last && note < last + 3)) {    // every third is enough of its range
                continue;
            }
            const float frequency = note_frequencies[note];
            const uint length = (uint) (seconds * sound_sample_rate);
            generate_instrument_samples(type, frequency, seconds, 0.5f, 0, old, length);
            const byte from_base = zox_tst_note_played(world, base, type, frequency, seconds, 0.5f, made, length);
            zox_tst_check(from_base, "[%s] note [%i] of [%.2fs] isn't made from its base sound", name, note, seconds);
            if (!from_base) {
                continue;
            }
            const double level = zox_tst_rms(made, length) / fmax(zox_tst_rms(old, length), 1e-6);
            const double tolerance = type == instrument_choir ? zox_tst_level_tolerance_choir : zox_tst_level_tolerance;
            zox_tst_check(fabs(level - 1) < tolerance,
                "[%s] note [%i] of [%.2fs] is [%.2f]x as loud as its old one", name, note, seconds, level);
            // and against the copy it was resampled to before
            const SoundData* samples = zox_get(base, SoundData);
            zox_tst_note_samples(type, samples->value, samples->length, frequency, seconds, 0.5f, 0, copied, length);
            const double as_copied = zox_tst_rms(made, length) / fmax(zox_tst_rms(copied, length), 1e-6);
            zox_tst_check(fabs(as_copied - 1) < 0.1, "[%s] note [%i] of [%.2fs] is [%.2f]x as loud as its resampled copy",
                name, note, seconds, as_copied);
            copied_worst = fabs(as_copied - 1) > fabs(copied_worst - 1) ? as_copied : copied_worst;
            const float expected = frequency * zox_tst_instrument_octave(type);
            const float pitch_old = expected > 0 ? zox_tst_instrument_pitch(old, length, expected) : 0;
            if (pitch_old > 0) {
                const float pitch = zox_tst_instrument_pitch(made, length, expected);
                zox_tst_check(fabsf(pitch - pitch_old) / pitch_old < 0.02f,
                    "[%s] note [%i] sounds at [%.1fhz], its old one at [%.1fhz]", name, note, pitch, pitch_old);
            }
            first = first ? first : note;
            last = note;
            longest = fmaxf(longest, seconds);
            quietest = fmin(quietest, level);
            loudest = fmax(loudest, level);
            compared++;
        }
        if (last) {
            zox_log("[tst] [%s] notes [%i] to [%i], up to [%.2fs], [%.2f] to [%.2f]x as loud, at most [%.3f]x its copy",
                name, first, last, longest, quietest, loudest, copied_worst);
        }
    }
    zox_tst_check(compared > 0, "no notes compared");
    zox_log("[tst] compared [%i] notes", compared);
    free(copied);
    free(made);
    free(old);
}

// are all of a holder's base sounds generated, every take
byte zox_tst_instruments_generated(ecs* world, entity holder) {
    zox_tst_waiting = "every instrument's base sound";
    int left = 0;
    for (byte type = instrument_none + 1; type < instrument_end; type++) {
        left += instrument_has_base(type) ? instrument_takes(type) : 0;
    }
    iter it = zox_children(world, holder);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            left -= instrument_base_entity(world, it.entities[i]) != 0;
        }
    }
    return !left;
}

byte zox_tst_instrument_notes_ready(ecs* world) {
    zox_tst_progress(++zox_tst_instrument_frames);
    if (!zox_tst_instruments) {
        zox_tst_instruments = spawn_instruments(world, 0);
        return 0;
    }
    if (!zox_tst_instruments_generated(world, zox_tst_instruments)) {
        return 0;
    }
    // a sound generated while they play
    if (!zox_tst_instrument_sound) {
        nosounds = 0;   // tests run --background, generated sounds wait for it
        sound_instruments = zox_tst_instruments;
        zox_tst_instrument_sound = spawn_sound_generated(world, prefab_sound_generated, instrument_choir, 294, 1, 0.5f);
        sound_instruments = 0;
        return 0;
    }
    zox_tst_waiting = "the generated sound";
    return !zox_has(zox_tst_instrument_sound, GenerateSound);
}

void zox_tst_instrument_notes_check(ecs* world) {
    static zox_tst_played_notes played;
    zox_tst_play_effects(&played, 2);   // nudge_hit_sound moves a realm's up to 2 either way
    zox_tst_compare_notes(world, zox_tst_instruments, &played);
    // spawned while they played: made from its instrument
    const entity choir = find_instrument(world, zox_tst_instruments, instrument_choir);
    zox_tst_check(zox_valid(zox_tst_instrument_sound) && zox_get_link(world, zox_tst_instrument_sound, InstrumentLink) == choir,
        "the generated sound didn't link its instrument");
    if (zox_valid(zox_tst_instrument_sound)) {
        const SoundNote* note = zox_get(zox_tst_instrument_sound, SoundNote);
        zox_tst_check(note->length == sound_sample_rate && !zox_get(zox_tst_instrument_sound, SoundData)->value,
            "the generated sound isn't read from its base sound, a note of [%u] samples", note->length);
        zox_tst_check(zox_getv(zox_tst_instrument_sound, SoundPeak) > 0, "the generated sound has no peak");
    }
}

void zox_tsts_instrument_notes() {
    zox_tst_add("instrument_notes", zox_tst_instrument_notes_ready, zox_tst_instrument_notes_check, 60);
    zox_tst_set_setup("instrument_notes", NULL, 1);
}
