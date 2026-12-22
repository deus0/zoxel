// What the device plays: a stretch of finished samples, made again every frame from the play position on (sys/mix.c)
//  - sdl's audio thread only copies them out (zox_mixer_stream), and fades out if it runs dry, never repeating
//  - a frame's stretch starts at the play position, so a new sound starts with the device's next block; if the device
//      took a block as it was made, it isn't used (its new sounds would start cut), the next frame makes it again
spinlock mixer_lock;
static MixerStream* mixer_device;   // the stream the device plays, only used under mixer_lock

static inline void zox_audio_lock() {
    spin_lock(&mixer_lock);
}
static inline void zox_audio_unlock() {
    spin_unlock(&mixer_lock);
}

MixerStream* mixer_stream_new() {
    MixerStream* stream = calloc(1, sizeof(MixerStream));
    stream->ready = calloc(2 * mixer_ahead_frames, sizeof(float));
    stream->making = calloc(2 * mixer_ahead_frames, sizeof(float));
    stream->fade_in = 1;
    return stream;
}

// plays a stream, or none
void mixer_stream_play(MixerStream* stream) {
    zox_audio_lock();
    mixer_device = stream;
    zox_audio_unlock();
}

void mixer_stream_free(MixerStream* stream) {
    // the device lets go of it first: its callback only reads it under the lock
    zox_audio_lock();
    if (mixer_device == stream) {
        mixer_device = NULL;
    }
    zox_audio_unlock();
    if (stream->dry) {
        zox_log(" - audio ran dry [%u] times", stream->dry);
    }
    free(stream->ready);
    free(stream->making);
    free(stream);
}

// begins this frame's stretch at the play position, whoever makes samples for it first
static inline void mixer_stream_begin(MixerStream* stream) {
    zox_audio_lock();
    if (!stream->begun) {
        stream->begun = 1;
        stream->pass++;
        stream->frame = stream->played;
    }
    zox_audio_unlock();
}

// the stretch is made: plays it from now on
static inline void mixer_stream_end(MixerStream* stream) {
    zox_audio_lock();
    const byte late = stream->played > stream->frame;
    const ulong left = stream->used ? stream->ready_frame + mixer_ahead_frames - stream->played : 0;
    // late but close to running dry: used anyway, from the play position
    if (!late || left < mixer_ahead_frames / 2) {
        float* const old = stream->ready;
        // what was playing eases into it: a sound that starts in it is heard from its middle
        const uint fade = !late ? 0 : left < mixer_fade_frames ? (uint) left : mixer_fade_frames;
        for (uint j = 0; j < 2 * fade; j++) {
            float* const to = &stream->making[2 * (stream->played - stream->frame) + j];
            const float from = old[2 * (stream->played - stream->ready_frame) + j];
            *to = from + (*to - from) * (j / 2) / fade;
        }
        stream->ready = stream->making;
        stream->ready_frame = stream->frame;
        stream->used = stream->pass;
        stream->making = old;
    }
    stream->begun = 0;
    zox_audio_unlock();
}

// copies frames of finished stereo samples out, on the audio thread
void zox_mixer_stream(float* out, int frames) {
    int count = 0;
    zox_audio_lock();
    MixerStream* stream = mixer_device;
    if (stream && stream->used) {
        const ulong end = stream->ready_frame + mixer_ahead_frames;
        const ulong left = end > stream->played ? end - stream->played : 0;
        count = left < (ulong) frames ? (int) left : frames;
        memcpy(out, stream->ready + 2 * (stream->played - stream->ready_frame), count * 2 * sizeof(float));
        stream->played += count;
    }
    memset(out + 2 * count, 0, (frames - count) * 2 * sizeof(float));
    if (stream && stream->used && (count < frames || stream->fade_in < 1 || stream->fade_out > 0)) {
        const float step = 1.0f / mixer_fade_frames;
        for (int j = 0; j < frames; j++) {
            const byte dry = j >= count;
            if (dry && !stream->is_dry) {
                stream->dry++;
                stream->fade_out = 1;
                stream->fade_in = 0;
            }
            stream->is_dry = dry;
            stream->fade_out = fmaxf(0, stream->fade_out - step);
            stream->fade_in = dry ? 0 : fminf(1, stream->fade_in + step);
            for (int c = 0; c < 2; c++) {
                out[2 * j + c] = out[2 * j + c] * stream->fade_in + stream->last[c] * stream->fade_out;
                if (!dry && stream->fade_out <= 0) {
                    stream->last[c] = out[2 * j + c];
                }
            }
        }
    } else if (count) {
        stream->last[0] = out[2 * count - 2];
        stream->last[1] = out[2 * count - 1];
    }
    zox_audio_unlock();
}
