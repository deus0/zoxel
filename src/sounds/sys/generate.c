// a note from its instrument's base sound (InstrumentLink), or by the instrument's function without one ready
//  - before its volume: its loudest sample goes to peak, sound_gain_system plays it at its volume and level by it
static inline byte generate_sound_samples(ecs* world, entity e, byte instrument, float frequency, float seconds,
    float noise, float* samples, uint length, float* peak)
{
    if (!is_instrument(instrument) || !length || seconds <= 0) {
        return 0;
    }
    const InstrumentData* data = &instruments[instrument];
    const SoundData* base = instrument_base_sound(world, zox_get_link(world, e, InstrumentLink));
    if (!base || !instrument_resample(instrument, base->value, base->length, frequency, samples, length)) {
        instrument_raw_samples(data, frequency, samples, length);
    }
    *peak = instrument_envelope_samples(data, seconds, noise, samples, length);
    return 1;
}

// todo: alter frequency over time during sound
void sound_generate_system(iter* it) {
    zox_sys_on_begin();
    if (nosounds || !master_volume) {
        return;
    }
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(InstrumentType);
    zox_sys_in(SoundLength);
    zox_sys_in(SoundFrequency);
    zox_sys_in(SoundData);
    zox_sys_out(SoundPeak);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SoundLength, soundLength);
        zox_sys_i(SoundFrequency, soundFrequency);
        zox_sys_i(InstrumentType, instrumentType);
        zox_sys_i(SoundData, soundData);
        zox_sys_o(SoundPeak, peak);
        zox_remove(e, GenerateSound);
        if (!soundData->value) {
            zox_logw("Sound Data missing in [sound_generate_system]");
            continue;
        }
        float noise = sound_noise * (zox_rand() % 101) / 100.0f;
        if (!generate_sound_samples(
            world,
            e,
            instrumentType->value,
            soundFrequency->value,
            soundLength->value,
            noise,
            soundData->value,
            soundData->length,
            &peak->value))
        {
            zox_logw("Unknown instrument [%i] in [sound_generate_system]", instrumentType->value);
        }
        zox_add(e, Dirty);
        zox_logv("+ generated sound (%f)", soundFrequency->value);
        zox_sys_increment();
    }
    zox_sys_on_end();
} zoxd_system(sound_generate_system);

// a few ms a worker a frame, the rest next frame (a realm's base sounds, ~90s of sound, at its music step)
double zox_instrument_budget_ms = 3.0;

// Generates instruments' base sounds once (pre/instrument.c), not played: their notes are made from them
void instrument_generate_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_budget(instrument_generate, zox_disable_process_skips ? 1000000 : zox_instrument_budget_ms);
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(InstrumentType);
    zox_sys_in(SoundData);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(InstrumentType, instrumentType);
        zox_sys_i(SoundData, soundData);
        if (zox_sys_budget_spent(instrument_generate)) {
            continue;
        }
        zox_sys_budget_start(instrument_generate);
        instrument_base_samples(instrumentType->value, soundData->value, soundData->length);
        zox_remove(e, GenerateInstrument);
        zox_sys_budget_end(instrument_generate);
        zox_sys_increment();
    }
    zox_sys_on_end();
} zoxd_system(instrument_generate_system);
