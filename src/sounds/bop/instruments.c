// The instruments, their sound functions and envelopes, generated into samples
//  - the original ones share the generate settings (sound_attack_multiplier etc), a note that
//      would clip is scaled down
//  - the ambient ones have their own: struck / plucked ones a quick attack (they decay themselves),
//      bowed / sung ones a slow attack, and they're normalized to the same loudness
//  - a realm's instrument entity (spawn_instruments) keeps a base sound, its notes are that resampled
//      (instrument_note_samples) then shaped by the same envelope and volume as a generated note
typedef float (*instrument_function)(float time, float frequency);
// a whole note at once, raw (for instruments with work that's the same through a note)
typedef void (*instrument_note_function)(float frequency, float* samples, uint length);

#define instrument_base_note 50         // D4, where a whole note's base sound is generated (note_frequencies)
#define instrument_cycle_samples 512    // a steady one's base: cycles this long (86hz)
#define instrument_period_cycles 8      // and its period, looped (sin_wave_4 and _9 turn once every 8 cycles)

typedef struct {
    const char* name;
    instrument_function sound;
    float attack;       // seconds (0: the shared sound_attack_multiplier, of the length)
    float release;      // of the length, fades out at the end (0: the shared dampen)
    byte normalize;
    instrument_note_function note;  // optional, used over sound for whole notes (synths have only this, and an attack)
    // its base sound: a steady one (each cycle the same) one period looped, the others a whole note base_seconds
    //  long at base_note (0: instrument_base_note); with neither its notes generate by its functions
    byte steady;
    float base_seconds;
    byte base_note;
    // how fast a struck one's ring dies (a second): resampled, it'd die faster the higher the note, put back
    float base_decay;
    const entity* graph;    // optional, makes its base sound in place of its functions (ins/graph.c)
} InstrumentData;

const InstrumentData instruments[instrument_end] = {
    [instrument_piano] = { "piano", piano_sound, .steady = 1 },
    [instrument_piano_square] = { "piano_square", piano_square_sound, .steady = 1 },
    [instrument_organ] = { "organ", organ_sound, .steady = 1, .graph = &sound_graph_organ },
    [instrument_edm] = { "edm", edm_sound, .steady = 1 },
    [instrument_guitar] = { "guitar", guitar_sound, .steady = 1 },
    [instrument_flute] = { "flute", flute_sound, .base_seconds = 5 },
    [instrument_violin] = { "violin", violin_sound, .base_seconds = 5 },
    [instrument_saxophone] = { "saxophone", saxophone_sound, .steady = 1 },
    [instrument_trumpet] = { "trumpet", trumpet_sound, .steady = 1 },
    [instrument_unique] = { "unique", unique_sound, .base_seconds = 5 },
    [instrument_soft_piano] = { "soft_piano", soft_piano_sound, 0.004f, 0.1f, 1, .base_seconds = 6, .base_note = 58, .base_decay = 1.35f },
    [instrument_harp] = { "harp", harp_sound, 0.002f, 0.1f, 1, .base_seconds = 4, .base_note = 55, .base_decay = 1.55f },
    [instrument_music_box] = { "music_box", music_box_sound, 0.002f, 0.1f, 1, .base_seconds = 4, .base_note = 62, .base_decay = 2.2f },
    [instrument_cello] = { "cello", cello_sound, 0.12f, 0.25f, 1, cello_note, .base_seconds = 10, .base_note = 43 },
    [instrument_choir] = { "choir", choir_sound, 0.3f, 0.3f, 1, choir_note, .base_seconds = 5.5f, .base_note = 54 },
    [instrument_bell] = { "bell", bell_sound, 0.003f, 0.1f, 1, .base_seconds = 6, .base_note = 50, .base_decay = 0.9f },
    [instrument_impact] = { "impact", impact_sound, 0.001f, 0.35f, 1, .base_seconds = 1, .base_note = 38, .base_decay = 17 },
    [instrument_whoosh] = { "whoosh", whoosh_sound, 0.08f, 0.55f, 1, .base_seconds = 1, .base_note = 42 },
    [instrument_knock] = { "knock", knock_sound, 0.001f, 0.35f, 1, .base_seconds = 1, .base_note = 47, .base_decay = 22 },
    [instrument_thud] = { "thud", thud_sound, 0.002f, 0.4f, 1, .base_seconds = 1, .base_note = 42, .base_decay = 13 },
    [instrument_crunch] = { "crunch", crunch_sound, 0.002f, 0.4f, 1, .base_seconds = 1, .base_note = 52, .base_decay = 15 },
    [instrument_tock] = { "tock", tock_sound, 0.001f, 0.35f, 1, .base_seconds = 1, .base_note = 51, .base_decay = 18 },
    [instrument_squelch] = { "squelch", squelch_sound, 0.004f, 0.4f, 1, .base_seconds = 1, .base_note = 45, .base_decay = 12 },
    [instrument_rustle] = { "rustle", rustle_sound, 0.02f, 0.3f, 1, .base_seconds = 1, .base_note = 60 },
    [instrument_creak] = { "creak", creak_sound, 0.03f, 0.3f, 1, .base_seconds = 1, .base_note = 35 },
    [instrument_shut] = { "shut", shut_sound, 0.001f, 0.4f, 1, .base_seconds = 1, .base_note = 37, .base_decay = 11 },
    [instrument_clink] = { "clink", clink_sound, 0.001f, 0.3f, 1, .base_seconds = 1.5f, .base_note = 74, .base_decay = 14 },
    [instrument_gulp] = { "gulp", gulp_sound, 0.004f, 0.35f, 1, .base_seconds = 1, .base_note = 40, .base_decay = 9 },
    [instrument_ethereal] = { "ethereal", ethereal_sound, 0.03f, 0.4f, 1, .base_seconds = 1, .base_note = 55 },
    [instrument_synth_pad] = { "synth_pad", NULL, 0.6f, 0.4f, 1, synth_pad_note, .base_seconds = 5, .base_note = 46 },
    [instrument_synth_glass] = { "synth_glass", NULL, 0.002f, 0.15f, 1, synth_glass_note, .base_seconds = 7.5f, .base_note = 65, .base_decay = 2.4f },
    [instrument_synth_bass] = { "synth_bass", NULL, 0.006f, 0.2f, 1, synth_bass_note, .base_seconds = 5 },
    [instrument_synth_lead] = { "synth_lead", NULL, 0.04f, 0.25f, 1, synth_lead_note, .base_seconds = 5.5f, .base_note = 60 },
    [instrument_synth_wind] = { "synth_wind", NULL, 0.8f, 0.45f, 1, synth_wind_note, .base_seconds = 5, .base_note = 45 },
};

static inline byte is_instrument(byte instrument) {
    return instrument > instrument_none && instrument < instrument_end && (instruments[instrument].sound || instruments[instrument].note);
}

// the raw note at a frequency, before its envelope, by the instrument's functions
static inline void instrument_raw_samples(const InstrumentData* data, float frequency, float* samples, uint length) {
    if (data->note) {
        data->note(frequency, samples, length);
        return;
    }
    for (uint j = 0; j < length; j++) {
        samples[j] = data->sound((float) (j / sample_rate_f), frequency);
    }
}

// gives a raw note its noise and envelope, returns its loudest sample
static inline float instrument_envelope_samples(const InstrumentData* data, float seconds, float noise, float* samples,
    uint length)
{
    float peak = 0;
    if (!data->attack) {
        // the original instruments, as they always sounded
        const float attack = sound_attack_multiplier * seconds;
        const float dampen = sound_dampen_multiplier * seconds;
        for (uint j = 0; j < length; j++) {
            const float time = (float) (j / sample_rate_f);
            float value = samples[j];
            if (noise) {
                value += noise * ((zox_rand() / (float) RAND_MAX) * 2.0f - 1.0f);
            }
            samples[j] = value * envelope(time, seconds, attack, dampen);
            peak = fmaxf(peak, fabsf(samples[j]));
        }
        return peak;
    }
    // ambient: shaped by its own attack and release
    const float attack = fminf(data->attack, seconds * 0.25f);
    const float release_start = seconds * (1 - data->release);
    for (uint j = 0; j < length; j++) {
        const float time = (float) (j / sample_rate_f);
        float value = samples[j];
        if (time < attack) {
            value *= time / attack;
        } else if (time > release_start) {
            const float t = 1 - (time - release_start) / (seconds - release_start);
            value *= t * t * (3 - 2 * t);
        }
        samples[j] = value;
        peak = fmaxf(peak, fabsf(value));
    }
    return peak;
}

// what an enveloped note is scaled by to play at a volume, from its loudest sample
//  - the original ones: some went past full scale and were cut off (saxophone on a fifth of its samples), a note that
//      would clip is scaled down instead, the rest are unchanged
//  - the ambient ones are normalized
static inline float instrument_gain(const InstrumentData* data, float volume, float peak) {
    if (peak <= 0) {
        return 0;
    }
    return data->attack ? 0.9f * volume / peak : fminf(volume, 0.95f / peak);
}

// shapes a raw note: noise, its envelope and volume
static inline void instrument_shape_samples(const InstrumentData* data, float seconds, float volume, float noise,
    float* samples, uint length)
{
    const float gain = instrument_gain(data, volume, instrument_envelope_samples(data, seconds, noise, samples, length));
    for (uint j = 0; j < length; j++) {
        samples[j] = clampf(samples[j] * gain, -1, 1);
    }
}

// fills samples (mono, sound_sample_rate) with a note, returns 0 for an unknown instrument
byte generate_instrument_samples(
    byte instrument,
    float frequency,
    float seconds,
    float volume,
    float noise,
    float* samples,
    uint length)
{
    if (!is_instrument(instrument) || !samples || !length || seconds <= 0) {
        return 0;
    }
    const InstrumentData* data = &instruments[instrument];
    instrument_raw_samples(data, frequency, samples, length);
    instrument_shape_samples(data, seconds, volume, noise, samples, length);
    return 1;
}

// does it keep a base sound
static inline byte instrument_has_base(byte instrument) {
    return is_instrument(instrument) && (instruments[instrument].steady || instruments[instrument].base_seconds > 0);
}

// its base sound's pitch: a steady one's cycle, or its whole note's
static inline float instrument_base_frequency(byte instrument) {
    if (instruments[instrument].steady) {
        return sample_rate_f / instrument_cycle_samples;
    }
    const byte note = instruments[instrument].base_note;
    return note_frequencies[note ? note : instrument_base_note];
}

// its base sound's samples: a steady one's period, or its whole note
static inline uint instrument_base_length(byte instrument) {
    if (instruments[instrument].steady) {
        return instrument_cycle_samples * instrument_period_cycles;
    }
    return (uint) (instruments[instrument].base_seconds * sound_sample_rate);
}

// generates its base sound, once: the raw note at its base frequency
void instrument_base_samples(byte instrument, float* samples, uint length) {
    if (instrument_has_base(instrument) && samples && length) {
        instrument_raw_samples(&instruments[instrument], instrument_base_frequency(instrument), samples, length);
    }
}

// the instrument's base sound (instrument_base_samples) resampled to a frequency, raw: a steady one's period looped, a
//  struck one's decay kept; 0 if a whole note's base is too short for it
byte instrument_resample(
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
byte instrument_note_samples(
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
    if (seconds <= 0 || !instrument_resample(instrument, base, base_length, frequency, samples, length)) {
        return 0;
    }
    instrument_shape_samples(&instruments[instrument], seconds, volume, noise, samples, length);
    return 1;
}
