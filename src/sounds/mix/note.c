// Notes read straight from their instrument's base sound as they play (sound_read_system), with no copy of their own
//  - each sample is the base sound's at the note's pitch, a struck one's decay put back, times its envelope, all by its
//      place in the note, so a stretch made again is the same samples

// where a note's loudest sample is guessed from: its base sound's loudest in each block, by its envelope and decay there
#define sound_peaks_block 128

void sound_block_peaks(SoundPeaks* peaks, const float* samples, uint length) {
    peaks->length = (length + sound_peaks_block - 1) / sound_peaks_block;
    peaks->value = calloc(peaks->length, sizeof(float));
    for (uint j = 0; j < length; j++) {
        float* peak = &peaks->value[j / sound_peaks_block];
        *peak = fmaxf(*peak, fabsf(samples[j]));
    }
}

// a note of an instrument from its base sound: 0 if it has none ready, or it's too short for it
byte sound_note_of(byte instrument, uint base_length, float frequency, uint length, SoundNote* note) {
    if (!instrument_has_base(instrument) || base_length < 2 || !length) {
        return 0;
    }
    const InstrumentData* data = &instruments[instrument];
    const double step = frequency / instrument_base_frequency(instrument);
    if (!data->steady && (length - 1) * step + 1 >= base_length) {
        return 0;
    }
    *note = (SoundNote) { .length = length, .step = step,
        .keep = data->steady ? 0 : (float) (data->base_decay * (step - 1) / sound_sample_rate) };
    return 1;
}

float sound_note_peak(const InstrumentData* data, const SoundNote* note, float seconds, const SoundPeaks* peaks,
    const float* base, uint base_length)
{
    float peak = 0;
    if (data->steady) {
        // its period loops all through the middle of its envelope
        for (uint i = 0; i < peaks->length; i++) {
            peak = fmaxf(peak, peaks->value[i]);
        }
        return peak;
    }
    const double samples = sound_peaks_block / note->step;    // of the note in a block
    float before = instrument_envelope(data, seconds, 0);
    for (uint i = 0; i < peaks->length && i * samples < note->length; i++) {
        const float at = (float) ((i + 1) * samples);
        const float after = instrument_envelope(data, seconds, at / sound_sample_rate);
        const float keep = expf(note->keep * (at - 0.5f * (float) samples));
        if (fabsf(after - before) > 0.05f) {
            // a quick attack passes in a block or two: each of their samples
            for (uint j = i * sound_peaks_block; j < (i + 1) * sound_peaks_block && j < base_length; j++) {
                const float envelope = instrument_envelope(data, seconds, (float) (j / note->step) / sound_sample_rate);
                peak = fmaxf(peak, fabsf(base[j]) * envelope * keep);
            }
        } else {
            peak = fmaxf(peak, peaks->value[i] * fmaxf(before, after) * keep);
        }
        before = after;
    }
    return peak;
}

// reads a stretch of a note at the cursor (in the note's samples), silent before it starts and past its end
void sound_note_read(const InstrumentData* data, const SoundNote* note, float seconds, const float* base, uint base_length,
    const SoundCursor* cursor, float* out)
{
    const uint start = cursor->wait < mixer_ahead_frames ? cursor->wait : mixer_ahead_frames;
    memset(out, 0, mixer_ahead_frames * sizeof(float));
    // the decay is a line over a few samples
    enum { line = 64 };
    const uint easing = sound_cursor_easing(cursor);
    const double eased = cursor->position + sound_ease_sum(cursor->speed, easing);
    float keep = note->keep ? expf((float) (note->keep * cursor->position)) : 1;
    for (uint j = start; j < mixer_ahead_frames; j += line) {
        const uint end = j + line < mixer_ahead_frames ? j + line : mixer_ahead_frames;
        const double next = sound_cursor_at(cursor, end - start, easing, eased);
        const float keep_next = note->keep ? expf((float) (note->keep * next)) : 1;
        const float keep_step = (keep_next - keep) / (end - j);
        for (uint i = j; i < end; i++) {
            const double position = sound_cursor_at(cursor, i - start, easing, eased);
            if (position >= note->length) {
                return;
            }
            const double at = position * note->step;
            uint from = (uint) at;
            const float t = (float) (at - from);
            uint to = from + 1;
            if (data->steady) {
                from %= base_length;
                to %= base_length;
            } else if (to >= base_length) {
                return;
            }
            out[i] = (base[from] + (base[to] - base[from]) * t) * (keep + keep_step * (i - j)) *
                instrument_envelope(data, seconds, (float) (position / sound_sample_rate));
        }
        keep = keep_next;
    }
}
