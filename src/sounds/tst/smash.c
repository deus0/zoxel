// tst: smash_takes, a smashed block's sound is one of its instrument's takes (InstrumentData takes)
//  - 16 smashes of one note use more than one take, and are read from it (SoundNote), with no samples of their own
//  - each take's note differs from the others', none is silent or clipped
//  - logs what a smash costs by its function and from a take, and what the takes hold
//  - writes tst/instruments/<name>_function_N.wav and <name>_take_N.wav, to listen to
//  - run: bash bsh/tst.sh smash_takes
#define zox_tst_smashes 16
#define zox_tst_smash_takes_max 8
static const SoundEffect* zox_tst_smash_effects[2] = { &break_sound_wood, &break_sound_clay };
static entity zox_tst_smash_instruments;
static entity zox_tst_smash_sounds[2][zox_tst_smashes];

static inline float zox_tst_smash_frequency(const SoundEffect* effect) {
    return note_frequencies[(effect->note_min + effect->note_max) / 2];
}

byte zox_tst_smash_takes_ready(ecs* world) {
    if (!zox_tst_smash_instruments) {
        zox_tst_smash_instruments = spawn_instruments(world, 0);
        return 0;
    }
    if (!zox_tst_instruments_generated(world, zox_tst_smash_instruments)) {
        return 0;
    }
    if (!zox_tst_smash_sounds[0][0]) {
        nosounds = 0;   // tests run --background, generated sounds wait for it
        sound_instruments = zox_tst_smash_instruments;
        for (int k = 0; k < 2; k++) {
            const SoundEffect* effect = zox_tst_smash_effects[k];
            for (int i = 0; i < zox_tst_smashes; i++) {
                zox_tst_smash_sounds[k][i] = spawn_sound_generated(world, prefab_sound_generated, effect->instrument,
                    zox_tst_smash_frequency(effect), effect->seconds_max, 1);
            }
        }
        sound_instruments = 0;
        return 0;
    }
    zox_tst_waiting = "the smashes";
    return !zox_has(zox_tst_smash_sounds[1][zox_tst_smashes - 1], GenerateSound);
}

static inline void zox_tst_smash_write(const char* name, const char* kind, int i, const float* samples, uint length) {
    char path[128];
    snprintf(path, sizeof(path), "instruments/%s_%s_%i.wav", name, kind, i + 1);
    save_wav(zox_tst_path(path), samples, length);
}

void zox_tst_smash_takes_check(ecs* world) {
    float* takes[zox_tst_smash_takes_max];
    for (int k = 0; k < 2; k++) {
        const SoundEffect* effect = zox_tst_smash_effects[k];
        const byte type = effect->instrument;
        const char* name = instruments[type].name;
        const float frequency = zox_tst_smash_frequency(effect), seconds = effect->seconds_max;
        const uint length = (uint) (seconds * sound_sample_rate);
        // the takes its smashes picked
        entity picked[zox_tst_smash_takes_max];
        int count = 0;
        for (int i = 0; i < zox_tst_smashes; i++) {
            const entity e = zox_tst_smash_sounds[k][i];
            zox_tst_check(zox_valid(e), "[%s] smash [%i] is gone", name, i);
            if (!zox_valid(e)) {
                continue;
            }
            zox_tst_check(zox_get(e, SoundNote)->length == length && !zox_get(e, SoundData)->value,
                "[%s] smash [%i] isn't read from a take", name, i);
            const entity instrument = zox_get_link(world, e, InstrumentLink);
            int at = 0;
            while (at < count && picked[at] != instrument) {
                at++;
            }
            if (at == count && count < zox_tst_smash_takes_max) {
                picked[count++] = instrument;
            }
        }
        zox_tst_check(count > 1 && count <= instrument_takes(type), "[%i] [%s] smashes used [%i] takes of [%i]",
            zox_tst_smashes, name, count, instrument_takes(type));
        // each played whole
        double reading = 0;
        for (int i = 0; i < count; i++) {
            takes[i] = calloc(length, sizeof(float));
            const double start = get_time_ms();
            const byte played = zox_tst_note_played(world, instrument_base_entity(world, picked[i]), type, frequency, seconds,
                1, takes[i], length);
            reading += get_time_ms() - start;
            float peak = 0;
            for (uint j = 0; j < length; j++) {
                peak = fmaxf(peak, fabsf(takes[i][j]));
            }
            zox_tst_check(played && peak > 0.3f && peak < 0.999f, "[%s] take [%i] has a peak of [%.2f]", name, i, peak);
            for (int other = 0; other < i; other++) {
                double change = 0, power = 0;
                for (uint j = 0; j < length; j++) {
                    change += (takes[i][j] - takes[other][j]) * (takes[i][j] - takes[other][j]);
                    power += takes[i][j] * takes[i][j];
                }
                zox_tst_check(change > power * 0.1, "[%s] takes [%i] and [%i] sound the same, [%.3f] apart", name, other, i,
                    sqrt(change / fmax(power, 1e-6)));
            }
            zox_tst_smash_write(name, "take", i, takes[i], length);
        }
        // by its function, each a note of its own
        const double start = get_time_ms();
        float* samples = malloc(length * sizeof(float));
        for (int i = 0; i < 4; i++) {
            generate_instrument_samples(type, frequency * powf(2, (i - 1.5f) / 12), seconds, 1, 0, samples, length);
        }
        const double generating = get_time_ms() - start;
        for (int i = 0; i < 4; i++) {
            generate_instrument_samples(type, frequency * powf(2, (i - 1.5f) / 12), seconds, 1, 0, samples, length);
            zox_tst_smash_write(name, "function", i, samples, length);
        }
        // as it starts: its loudest sample is all it works out, the rest is read a stretch a frame
        const entity base = instrument_base_entity(world, picked[0]);
        const SoundData* data = zox_get(base, SoundData);
        SoundNote note;
        const double before = get_time_ms();
        for (int i = 0; i < 100; i++) {
            sound_note_of(type, data->length, frequency, length, &note);
            const volatile float peak = sound_note_peak(&instruments[type], &note, seconds, zox_get(base, SoundPeaks),
                data->value, data->length);
            (void) peak;
        }
        const double starting = (get_time_ms() - before) / 100;
        const double making = get_time_ms();
        float* made = malloc(data->length * sizeof(float));
        instrument_base_samples(type, frequency, made, data->length);
        char what[64];
        const struct { const char* kind; double value; const char* unit; } costs[] = {
            { "by_function", generating / 4, "ms" },
            { "take_start", starting, "ms" },
            { "take_read_whole", reading / count, "ms" },
            { "takes_making", (get_time_ms() - making) * instrument_takes(type), "ms" },
            { "takes_memory", instrument_takes(type) * data->length * sizeof(float) / (1024.0 * 1024.0), "mb" },
        };
        for (uint i = 0; i < sizeof(costs) / sizeof(costs[0]); i++) {
            snprintf(what, sizeof(what), "%s_%s", name, costs[i].kind);
            zox_tst_perf(what, costs[i].value, costs[i].unit);
        }
        free(made);
        free(samples);
        for (int i = 0; i < count; i++) {
            free(takes[i]);
        }
    }
}

void zox_tsts_smash_takes() {
    zox_tst_add("smash_takes", zox_tst_smash_takes_ready, zox_tst_smash_takes_check, 30);
    zox_tst_set_setup("smash_takes", NULL, 1);
}
