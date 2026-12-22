// tst: instrument_notes, notes made from instrument entities' base sounds sound as the old generated ones
//  - spawns the instruments (spawn_instruments), waits for every base sound
//  - each note the jingles, effects and hit sounds play, as long as they play it: made from the base sound
//      (instrument_note_samples) against the same note by its function (generate_instrument_samples):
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
    // items' eating and drinking
    const SoundEffect gulp = { "gulp", instrument_gulp, 38, 42, 0.22f, 0.26f, 1.6f, 1.8f };
    zox_tst_play_effect(played, &gulp, 0);
}

// each played note made from its instrument's base sound against the same note by its function: pitch and level (rms)
void zox_tst_compare_notes(ecs* world, entity holder, const zox_tst_played_notes* played) {
    float* old = malloc(MAX_SOUND_DATA * sizeof(float));
    float* made = malloc(MAX_SOUND_DATA * sizeof(float));
    int compared = 0;
    for (byte type = instrument_none + 1; type < instrument_end; type++) {
        const char* name = instruments[type].name;
        const SoundData* base = instrument_base_sound(world, find_instrument(world, holder, type));
        zox_tst_check(base, "[%s] has no base sound", name);
        int first = 0, last = 0;
        double quietest = 1e6, loudest = 0;
        float longest = 0;
        for (int note = 1; base && note < notes_max; note++) {
            const float seconds = played->seconds[type][note];
            if (seconds <= 0) {
                continue;
            }
            const float frequency = note_frequencies[note];
            const uint length = (uint) (seconds * sound_sample_rate);
            generate_instrument_samples(type, frequency, seconds, 0.5f, 0, old, length);
            const byte from_base = instrument_note_samples(type, base->value, base->length, frequency, seconds, 0.5f, 0,
                made, length);
            zox_tst_check(from_base, "[%s] note [%i] of [%.2fs] isn't made from its base sound", name, note, seconds);
            if (!from_base) {
                continue;
            }
            const double level = zox_tst_rms(made, length) / fmax(zox_tst_rms(old, length), 1e-6);
            const double tolerance = type == instrument_choir ? zox_tst_level_tolerance_choir : zox_tst_level_tolerance;
            zox_tst_check(fabs(level - 1) < tolerance,
                "[%s] note [%i] of [%.2fs] is [%.2f]x as loud as its old one", name, note, seconds, level);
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
            zox_log("[tst] [%s] notes [%i] to [%i], up to [%.2fs], [%.2f] to [%.2f]x as loud", name, first, last,
                longest, quietest, loudest);
        }
    }
    zox_tst_check(compared > 0, "no notes compared");
    zox_log("[tst] compared [%i] notes", compared);
    free(made);
    free(old);
}

// are all of a holder's base sounds generated
byte zox_tst_instruments_generated(ecs* world, entity holder) {
    zox_tst_waiting = "every instrument's base sound";
    for (byte type = instrument_none + 1; type < instrument_end; type++) {
        if (instrument_has_base(type) && !instrument_base_sound(world, find_instrument(world, holder, type))) {
            return 0;
        }
    }
    return 1;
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
        const uint length = sound_sample_rate;
        float* made = malloc(length * sizeof(float));
        const SoundData* data = zox_get(zox_tst_instrument_sound, SoundData);
        const SoundData* base = instrument_base_sound(world, choir);
        instrument_resample(instrument_choir, base->value, base->length, 294, made, length);
        const float peak = instrument_envelope_samples(&instruments[instrument_choir], 1, 0, made, length);
        zox_tst_check(zox_getv(zox_tst_instrument_sound, SoundPeak) == peak, "the generated sound's peak is [%.3f], not [%.3f]",
            zox_getv(zox_tst_instrument_sound, SoundPeak), peak);
        int differ = 0;
        for (uint j = 0; j < length && j < data->length; j++) {
            differ += fabsf(data->value[j] - made[j]) > 0.0001f;
        }
        zox_tst_check(differ == 0, "the generated sound differs from its instrument's note on [%i] samples", differ);
        free(made);
    }
}

void zox_tsts_instrument_notes() {
    zox_tst_add("instrument_notes", zox_tst_instrument_notes_ready, zox_tst_instrument_notes_check, 60);
    zox_tst_set_setup("instrument_notes", NULL, 1);
}
