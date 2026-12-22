// Mixing: every frame each playing sound makes its next stretch of samples again, from the device's play position on,
//  and the mixers sum them (sys/mix.c)
//  - a stretch the device played past before it was ready isn't used, so what a stretch moves on is kept twice: `now`
//      as the last used one began, `next` as the one being made begins (mix_settle)

// from one value to another over mixer_ease_frames
typedef struct {
    float from;
    float to;
    uint done;          // samples of it before its stretch's first
} SoundEase;

// where a sound is read
typedef struct {
    ulong frame;        // the device's, as its stretch began
    double position;    // in its samples
    uint wait;          // samples left before it starts (SoundDelay)
    SoundEase speed;    // samples read each sample
} SoundCursor;

// a note read from its instrument's base sound as it plays (mix/note.c), no samples of its own
typedef struct {
    uint length;        // in samples, 0: it has its own (SoundData)
    float keep;         // a struck one's decay put back, as it's read faster (a sample)
    double step;        // base samples read each of its samples: its pitch
} SoundNote;
zoxc_custom(SoundNote);

// a base sound's loudest sample in each sound_peaks_block, a note's loudest is worked out from them
typedef struct {
    uint length;
    float* value;
} SoundPeaks;
zoxc_custom(SoundPeaks);

// reads a sound at its speed (sound_read_system) into its samples (mono, mixer_ahead_frames)
typedef struct {
    uint pass;          // the pass `next` is of, 0 before its first
    byte started;
    byte located;       // offset is last frame's
    byte ending;        // its samples are gone, what it has made fades out
    float3 offset;      // from the listener, for doppler
    uint left;          // samples left to play
    SoundCursor now;
    SoundCursor next;
    float* value;
} SoundRead;
zoxc_custom(SoundRead);

typedef struct {
    ulong frame;
    SoundEase volume;
    SoundEase left;
    SoundEase right;
} SoundGainEase;

// its volume, fade, distance and pan (sound_gain_system), from its SoundRead's samples into its SoundStretch
typedef struct {
    uint pass;
    byte started;
    SoundGainEase now;
    SoundGainEase next;
} SoundGain;
zoxc_custom(SoundGain);

// the samples a mixer sums (stereo, mixer_ahead_frames): a playing sound's or a mixer's own
typedef struct {
    float* value;
} SoundStretch;
zoxc_custom(SoundStretch);

typedef struct {
    ulong frame;
    SoundEase level;
} MixerLevelEase;

// a mixer's level (its MixerType's setting)
typedef struct {
    uint pass;
    byte started;
    MixerLevelEase now;
    MixerLevelEase next;
} MixerLevel;
zoxc_custom(MixerLevel);

typedef struct {
    ulong frame;
    float state[4];     // two one pole stages, left and right
    float open;         // the filter's coefficient, 1 the sound as it is
    float target;
} MuffleState;

// under water: a low pass over all of a mixer's samples (mix/muffle.c)
typedef struct {
    uint pass;
    byte started;
    MuffleState now;
    MuffleState next;
    float* input;       // what it filtered from `now`, to move its state on over what was played
    float* input_next;
} MixerMuffle;
zoxc_custom(MixerMuffle);

// what the device plays, the master mixer's (mix/output.c); memory of its own, the device's callback can't touch the world
typedef struct {
    float* ready;       // the samples to play (stereo, mixer_ahead_frames), from ready_frame
    float* making;      // the stretch being made, from frame
    ulong ready_frame;
    ulong frame;
    ulong played;       // the device's play position
    uint pass;          // the stretch being made, and the last one used
    uint used;
    byte begun;
    // running dry: the last sample fades out, the next ones in
    uint dry;           // times it ran dry
    byte is_dry;
    float last[2];
    float fade_out;
    float fade_in;
} MixerStream;

typedef struct {
    MixerStream* value;
} MixerOutput;
zoxc_custom(MixerOutput);

typedef enum {
    mixer_type_master,
    mixer_type_music,
    mixer_type_effects,
} MixerTypes;

zox_tag(Mixer);
zoxc_byte(MixerType);       // whose level it has
zox_tag(MixerLink);         // a sound or a mixer to the mixer that sums it
zox_tag(SoundPlaying);      // read and mixed until it has finished
zox_tag(SoundPaused);       // a playing one held where it is, silent, till this is off it
zox_tag(SoundSourceLink);   // a 3D sound to what makes it, it moves with it
zoxc_float(SoundFade);      // over its volume, i.e. its song fading (musics)
zoxc_float(SoundPeak);      // a generated sound's loudest sample, its instrument's gain is by it

static void free_samples(float** samples) {
    if (*samples) {
        free(*samples);
        *samples = NULL;
    }
}

void on_destroyed_SoundRead(iter* it) {
    zox_sys_begin();
    zox_sys_out(SoundRead);
    for (int i = 0; i < it->count; i++) {
        free_samples(&SoundRead_[i].value);
    }
}

void on_destroyed_SoundPeaks(iter* it) {
    zox_sys_begin();
    zox_sys_out(SoundPeaks);
    for (int i = 0; i < it->count; i++) {
        free_samples(&SoundPeaks_[i].value);
    }
}

void on_destroyed_SoundStretch(iter* it) {
    zox_sys_begin();
    zox_sys_out(SoundStretch);
    for (int i = 0; i < it->count; i++) {
        free_samples(&SoundStretch_[i].value);
    }
}

void on_destroyed_MixerMuffle(iter* it) {
    zox_sys_begin();
    zox_sys_out(MixerMuffle);
    for (int i = 0; i < it->count; i++) {
        free_samples(&MixerMuffle_[i].input);
        free_samples(&MixerMuffle_[i].input_next);
    }
}

void mixer_stream_free(MixerStream* stream);

void on_destroyed_MixerOutput(iter* it) {
    zox_sys_begin();
    zox_sys_out(MixerOutput);
    for (int i = 0; i < it->count; i++) {
        if (MixerOutput_[i].value) {
            mixer_stream_free(MixerOutput_[i].value);
            MixerOutput_[i].value = NULL;
        }
    }
}

void zox_components_mixer(ecs* world) {
    zoxd(SoundNote);
    zoxd_dest(SoundPeaks);
    zoxd_dest(SoundRead);
    zoxd(SoundGain);
    zoxd_dest(SoundStretch);
    zoxd(MixerLevel);
    zoxd_dest(MixerMuffle);
    zoxd_dest(MixerOutput);
    zoxd_tag(Mixer);
    zoxd_byte(MixerType);
    zoxd_nf_link(MixerLink);
    zoxd_tag(SoundPlaying);
    zoxd_tag(SoundPaused);
    zoxd_nf_link(SoundSourceLink);
    zoxd_float(SoundFade);
    zoxd_float(SoundPeak);
}
