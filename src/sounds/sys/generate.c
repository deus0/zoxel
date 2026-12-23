// a sound as a note of its instrument's base sound (InstrumentLink), read from it as it plays; 0 without one ready
//  - its loudest sample goes to peak, sound_gain_system plays it at its volume and level by it
static inline byte generate_sound_note(ecs* world, entity e, byte instrument, float frequency, float seconds, uint length,
    SoundNote* note, float* peak)
{
    const entity base = instrument_base_entity(world, zox_get_link(world, e, InstrumentLink));
    const SoundData* data = base ? zox_get(base, SoundData) : NULL;
    const SoundPeaks* peaks = base ? zox_get(base, SoundPeaks) : NULL;
    if (!data || !peaks || !sound_note_of(instrument, data->length, frequency, length, note)) {
        return 0;
    }
    *peak = sound_note_peak(&instruments[instrument], note, seconds, peaks, data->value, data->length);
    return 1;
}

// a sound's own samples by its instrument's function, before its volume
static inline byte generate_sound_samples(byte instrument, float frequency, float seconds, float noise, SoundData* data,
    float* peak)
{
    if (!is_instrument(instrument) || !data->length || seconds <= 0) {
        return 0;
    }
    if (!data->value) {
        data->value = soundpool_alloc(data->length);
    }
    instrument_raw_samples(&instruments[instrument], frequency, data->value, data->length);
    *peak = instrument_envelope_samples(&instruments[instrument], seconds, noise, data->value, data->length);
    return 1;
}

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
    zox_sys_out(SoundData);
    zox_sys_out(SoundPeak);
    zox_sys_out(SoundNote);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(InstrumentType, instrument);
        zox_sys_i(SoundLength, seconds);
        zox_sys_i(SoundFrequency, frequency);
        zox_sys_o(SoundData, data);
        zox_sys_o(SoundPeak, peak);
        zox_sys_o(SoundNote, note);
        zox_remove(e, GenerateSound);
        const float noise = sound_noise * (zox_rand() % 101) / 100.0f;
        if (!generate_sound_note(world, e, instrument->value, frequency->value, seconds->value, data->length, note, &peak->value) &&
            !generate_sound_samples(instrument->value, frequency->value, seconds->value, noise, data, &peak->value))
        {
            zox_logw("Unknown instrument [%i] in [sound_generate_system]", instrument->value);
            continue;
        }
        zox_add(e, Dirty);
        zox_logv("+ generated sound (%f)", frequency->value);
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
    zox_sys_in(SoundFrequency);
    zox_sys_in(SoundData);
    zox_sys_out(SoundPeaks);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(InstrumentType, instrumentType);
        zox_sys_i(SoundFrequency, frequency);
        zox_sys_i(SoundData, soundData);
        zox_sys_o(SoundPeaks, peaks);
        if (zox_sys_budget_spent(instrument_generate)) {
            continue;
        }
        zox_sys_budget_start(instrument_generate);
        instrument_base_samples(instrumentType->value, frequency->value, soundData->value, soundData->length);
        sound_block_peaks(peaks, soundData->value, soundData->length);
        zox_remove(e, GenerateInstrument);
        zox_sys_budget_end(instrument_generate);
        zox_sys_increment();
    }
    zox_sys_on_end();
} zoxd_system(instrument_generate_system);
