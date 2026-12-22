// The underwater muffle, an effect on all of a mixer's samples: a low pass (two one pole stages), eased in and out
#define mixer_muffle_cutoff 500.0f  // hz, under water
#define mixer_muffle_ease 0.0005f   // per sample, about 45ms to ease the filter in or out

// moves the filter on over input, writes what passes to out (or nowhere)
static inline void muffle_filter(MuffleState* filter, const float* input, float* out, uint frames) {
    if (filter->open == 1 && filter->target == 1) {
        if (frames) {
            for (int c = 0; c < 4; c++) {
                filter->state[c] = input[2 * (frames - 1) + c % 2];
            }
        }
        return;     // open: the samples as they are
    }
    float* state = filter->state;
    for (uint j = 0; j < frames; j++) {
        filter->open += (filter->target - filter->open) * mixer_muffle_ease;
        if (filter->target == 1 && filter->open > 0.9999f) {
            filter->open = 1;
        }
        for (int c = 0; c < 2; c++) {
            state[c] += (input[2 * j + c] - state[c]) * filter->open;
            state[2 + c] += (state[c] - state[2 + c]) * filter->open;
            if (out) {
                out[2 * j + c] = state[2 + c];
            }
        }
    }
}

// filters a mixer's stretch in place
static inline void mixer_muffle(MixerMuffle* muffle, const MixerStream* stream, float* samples) {
    if (!muffle->input) {
        muffle->input = calloc(2 * mixer_ahead_frames, sizeof(float));
        muffle->input_next = calloc(2 * mixer_ahead_frames, sizeof(float));
        muffle->now.open = muffle->now.target = 1;
        muffle->now.frame = stream->frame;
    }
    const byte used = muffle->pass && muffle->pass == stream->used;
    mix_settle(muffle, stream);
    if (used) {
        float* const old = muffle->input;
        muffle->input = muffle->input_next;
        muffle->input_next = old;
    }
    // on over what was played since, then this stretch from there
    MuffleState filter = muffle->now;
    const ulong played = stream->frame - filter.frame;
    muffle_filter(&filter, muffle->input, NULL, played < mixer_ahead_frames ? (uint) played : mixer_ahead_frames);
    filter.frame = stream->frame;
    filter.target = sound_underwater ? 1 - expf(-2 * M_PI * mixer_muffle_cutoff / sound_sample_rate) : 1;
    muffle->next = filter;
    memcpy(muffle->input_next, samples, 2 * mixer_ahead_frames * sizeof(float));
    muffle_filter(&filter, muffle->input_next, samples, mixer_ahead_frames);
}
