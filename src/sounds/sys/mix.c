// Mixing, every frame (doc/modules/audio.md The mixers): each playing sound makes its next stretch of samples again, from
//  the device's play position (stream->frame) on, then the mixers sum them
//  1. sound_read_system: its place and speed (doppler), its samples read at it, mono
//  2. effects on those samples, each a component and a system of its own between the two (none yet); the same samples
//      must come out however many times a stretch is made: random ones by the sound's seed and the sample's index
//  3. sound_gain_system: volume, fade, distance and pan, into its stereo stretch
//  4. mixer_sum_system: the master sums what feeds it (mixers first sum theirs), each at its level, muffled under
//      water, limited, and the device plays it
//  - 1 to 3 are in one phase with no merge between: flecs splits a table's rows the same for each, so a sound's are on
//      one thread, in order; 4 is after the next barrier
#define mixer_limit_knee 0.8f

static inline byte mixing_off() {
    return !audio_enabled || nosounds;
}

// the stream a mixer ends up in, through the mixers it feeds, 0 for one that feeds none
static inline MixerStream* mixer_stream_of(ecs* world, entity mixer) {
    for (entity next = mixer; zox_valid(next); next = zox_get_link(world, next, MixerLink)) {
        if (zox_has(next, MixerOutput)) {
            return zox_get(next, MixerOutput)->value;
        }
    }
    return NULL;
}

// a mixer's level (set/volume.c)
static inline float mixer_type_level(byte type) {
    switch (type) {
        case mixer_type_master:
            return master_volume;
        case mixer_type_music:
            return get_volume_music();
        default:
            return get_volume_sfx();
    }
}

// how loud a mixer's sounds end up: its level times those it feeds
static inline float mixer_total_level(ecs* world, entity mixer) {
    float level = 1;
    for (entity next = mixer; zox_valid(next); next = zox_get_link(world, next, MixerLink)) {
        level *= mixer_type_level(zox_getv(next, MixerType));
    }
    return level;
}

static inline byte get_sound_listener(ecs* world, float3* position, float4* rotation) {
    iter it = zox_each(world, SoundListener);
    byte found = 0;
    while (!found && zox_each_next(it)) {
        for (int i = 0; i < it.count && !found; i++) {
            const Position3D* at = zox_get(it.entities[i], Position3D);
            const Rotation3D* turned = zox_get(it.entities[i], Rotation3D);
            if (at && turned) {
                *position = at->value;
                *rotation = turned->value;
                found = 1;
            }
        }
    }
    if (found) {
        zox_children_end(it);
    }
    return found;
}

// reads a stretch from data at the cursor (linear interpolation), silent before it starts and past its end
void sound_read(const float* data, uint length, const SoundCursor* cursor, float* out) {
    uint j = 0;
    for (; j < cursor->wait && j < mixer_ahead_frames; j++) {
        out[j] = 0;
    }
    const uint start = j;
    const SoundEase speed = cursor->speed;
    if (speed.from == 1 && speed.to == 1 && cursor->position == (uint) cursor->position) {
        const uint at = (uint) cursor->position;
        const uint left = at < length ? length - at : 0;
        const uint room = mixer_ahead_frames - start;
        const uint count = left < room ? left : room;
        memcpy(out + start, data + at, count * sizeof(float));
        j += count;
    } else {
        const uint easing = sound_cursor_easing(cursor);
        const double eased = cursor->position + sound_ease_sum(speed, easing);
        for (; j < mixer_ahead_frames; j++) {
            const double position = sound_cursor_at(cursor, j - start, easing, eased);
            const uint i = (uint) position;
            if (i >= length) {
                break;
            }
            const float t = (float) (position - i);
            const float next = i + 1 < length ? data[i + 1] : 0;
            out[j] = data[i] + (next - data[i]) * t;
        }
    }
    if (j < mixer_ahead_frames) {
        memset(out + j, 0, (mixer_ahead_frames - j) * sizeof(float));
    }
}

// a sound whose samples went (its realm's instruments, with the realm): what it had made goes on, fading out, then it goes
static inline byte sound_read_ending(SoundRead* read, const MixerStream* stream) {
    const ulong played = read->started ? stream->frame - read->now.frame : mixer_ahead_frames;
    if (read->ending || !read->value || played >= mixer_ahead_frames) {
        return 0;
    }
    read->ending = 1;
    const uint left = mixer_ahead_frames - (uint) played;
    memmove(read->value, read->value + played, left * sizeof(float));
    memset(read->value + left, 0, played * sizeof(float));
    const SoundEase fade = { 1, 0, 0 };
    for (uint j = 0; j < mixer_ahead_frames; j++) {
        read->value[j] *= sound_ease_at(fade, j);
    }
    return 1;
}

void sound_read_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SoundData);      // optional
    zox_sys_in(SoundDataRef);   // optional
    zox_sys_in(SoundNote);      // optional
    zox_sys_in(InstrumentType); // optional
    zox_sys_in(SoundLength);    // optional
    zox_sys_in(SoundDelay);     // optional
    zox_sys_out(SoundPosition); // optional
    zox_sys_out(SoundRead);
    float3 listener;
    float4 listener_rotation;
    const byte listening = get_sound_listener(world, &listener, &listener_rotation);
    init_delta_time();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(SoundRead, read);
        MixerStream* stream = mixer_stream_of(world, zox_get_link(world, e, MixerLink));
        if (mixing_off() || !stream) {
            zox_delete(e);
            continue;
        }
        const SoundNote* note = SoundNote_ && SoundNote_[i].length ? &SoundNote_[i] : NULL;
        SoundData samples = SoundData_ ? SoundData_[i] : (SoundData) { 0 };
        if (note) {
            const SoundData* base = instrument_base_sound(world, zox_get_link(world, e, InstrumentLink));
            samples = base ? *base : (SoundData) { 0 };
        } else if (SoundDataRef_) {
            samples = (SoundData) { SoundDataRef_[i].length, SoundDataRef_[i].value };
        }
        const uint length = note ? note->length : samples.length;
        mixer_stream_begin(stream);
        mix_settle(read, stream);
        if (!samples.value) {
            if (!sound_read_ending(read, stream)) {
                zox_delete(e);
            }
            continue;
        }
        // where it is, moving with its source
        float doppler = 1;
        if (SoundPosition_) {
            const entity source = zox_get_link(world, e, SoundSourceLink);
            if (zox_valid(source) && zox_has(source, Position3D)) {
                SoundPosition_[i].value = zox_getv(source, Position3D);
            }
            if (listening) {
                const float3 offset = float3_subtract(SoundPosition_[i].value, listener);
                if (read->located) {
                    doppler = sound_doppler(read->offset, offset, delta_time);
                }
                read->offset = offset;
            }
            read->located = listening;
        }
        if (read->started) {
            read->next = sound_cursor_move(read->now, stream->frame);
        } else {
            read->next = (SoundCursor) {
                .frame = stream->frame,
                .wait = SoundDelay_ && SoundDelay_[i].value > 0 ? (uint) (SoundDelay_[i].value * sound_sample_rate) : 0,
                .speed = { doppler, doppler, 0 },
            };
        }
        // paused: slowed to a stop as its volume eases to 0 (sound_gain_system)
        read->next.speed = sound_ease_to(read->next.speed, 0, zox_has(e, SoundPaused) ? 0 : doppler);
        if (read->next.position >= length) {
            zox_delete(e);  // the device has played it all
            continue;
        }
        read->left = read->next.wait + (uint) ((length - read->next.position) / doppler);
        if (!read->value) {
            read->value = malloc(mixer_ahead_frames * sizeof(float));
        }
        if (note) {
            sound_note_read(&instruments[InstrumentType_[i].value], note, (float) SoundLength_[i].value, samples.value,
                samples.length, &read->next, read->value);
        } else {
            sound_read(samples.value, length, &read->next, read->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(sound_read_system);

void sound_gain_system(iter* it) {
    zox_sys_on_begin();
    if (mixing_off()) {
        return;
    }
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SoundVolume);
    zox_sys_in(SoundFade);          // optional
    zox_sys_in(InstrumentType);     // optional
    zox_sys_in(SoundPeak);          // optional
    zox_sys_in(SoundPosition);      // optional
    zox_sys_in(SoundRead);
    zox_sys_out(SoundGain);
    zox_sys_out(SoundStretch);
    float3 listener;
    float4 listener_rotation;
    const byte listening = get_sound_listener(world, &listener, &listener_rotation);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SoundRead, read);
        zox_sys_o(SoundGain, gain);
        zox_sys_o(SoundStretch, stretch);
        const entity mixer = zox_get_link(world, e, MixerLink);
        const MixerStream* stream = mixer_stream_of(world, mixer);
        if (!stream || read->pass != stream->pass || !read->value) {
            continue;
        }
        mix_settle(gain, stream);
        const ulong played = gain->started ? stream->frame - gain->now.frame : 0;
        // heard at its mixers' level: no louder than full scale there, as its instrument limits it
        const float level = fmaxf(mixer_total_level(world, mixer), 0.0001f);
        const float full = 1 / level;
        float volume = zox_has(e, SoundPaused) ? 0 : SoundVolume_[i].value * (SoundFade_ ? SoundFade_[i].value : 1);
        if (InstrumentType_ && SoundPeak_ && SoundPeak_[i].value > 0) {
            volume = instrument_gain(&instruments[InstrumentType_[i].value], volume * level, SoundPeak_[i].value) / level;
        }
        SoundGains ears = sound_gains_center;
        if (SoundPosition_ && listening) {
            ears = sound_spatial_gains(listener, listener_rotation, SoundPosition_[i].value);
        } else if (SoundPosition_ && gain->started) {
            // its listener's gone: as it was last heard
            ears = (SoundGains) { gain->now.left.to, gain->now.right.to };
        }
        if (gain->started) {
            gain->next = (SoundGainEase) { stream->frame, sound_ease_to(gain->now.volume, played, volume),
                sound_ease_to(gain->now.left, played, ears.left), sound_ease_to(gain->now.right, played, ears.right) };
        } else {
            if (SoundPosition_ && sound_gains_silent(ears)) {
                zox_delete(e);  // too far away to hear as it starts
                continue;
            }
            gain->next = (SoundGainEase) { stream->frame, { volume, volume, 0 }, { ears.left, ears.left, 0 },
                { ears.right, ears.right, 0 } };
        }
        if (!stretch->value) {
            stretch->value = malloc(2 * mixer_ahead_frames * sizeof(float));
        }
        const SoundGainEase* next = &gain->next;
        const float* samples = read->value;
        float* out = stretch->value;
        for (uint j = 0; j < mixer_ease_frames; j++) {
            const float value = clampf(samples[j] * sound_ease_at(next->volume, j), -full, full);
            out[2 * j] = value * sound_ease_at(next->left, j);
            out[2 * j + 1] = value * sound_ease_at(next->right, j);
        }
        for (uint j = mixer_ease_frames; j < mixer_ahead_frames; j++) {
            const float value = clampf(samples[j] * volume, -full, full);
            out[2 * j] = value * ears.left;
            out[2 * j + 1] = value * ears.right;
        }
    }
    zox_sys_on_end();
} zoxd_system(sound_gain_system);

static inline float mixer_limit(float value) {
    const float magnitude = fabsf(value);
    if (magnitude <= mixer_limit_knee) {
        return value;
    }
    const float over = (magnitude - mixer_limit_knee) / (1 - mixer_limit_knee);
    const float limited = mixer_limit_knee + (1 - mixer_limit_knee) * tanhf(over);
    return value < 0 ? -limited : limited;
}

// over mixer_sounds_max playing: the closest to finishing make way (ones just started don't), returns how many go
static inline int mixer_make_way(ecs* world, entity mixer, const MixerStream* stream, entity* going, int max) {
    int playing = 0;
    zox_each_linked(world, MixerLink, mixer, e) {
        playing += zox_has(e, SoundPlaying);
    }
    int count = 0;
    for (int over = playing - mixer_sounds_max; over > 0 && count < max; over--) {
        entity least = 0;
        uint least_left = UINT32_MAX;
        zox_each_linked(world, MixerLink, mixer, e) {
            const SoundRead* read = zox_get(e, SoundRead);
            if (!read || read->pass != stream->pass) {
                continue;
            }
            byte gone = 0;
            for (int i = 0; i < count; i++) {
                gone |= going[i] == e;
            }
            const uint left = read->started ? read->left : UINT32_MAX - 1;
            if (!gone && left < least_left) {
                least = e;
                least_left = left;
            }
        }
        if (!least) {
            break;
        }
        going[count++] = least;
        zox_delete(least);
    }
    return count;
}

// sums what feeds a mixer into its stretch, at its level
static void mixer_sum(ecs* world, entity mixer, MixerStream* stream) {
    SoundStretch* stretch = zox_getm(mixer, SoundStretch);
    MixerLevel* level = zox_getm(mixer, MixerLevel);
    if (!stretch->value) {
        stretch->value = malloc(2 * mixer_ahead_frames * sizeof(float));
    }
    float* out = stretch->value;
    memset(out, 0, 2 * mixer_ahead_frames * sizeof(float));
    entity going[mixer_sounds_max];
    const int going_count = mixer_make_way(world, mixer, stream, going, mixer_sounds_max);
    zox_each_linked(world, MixerLink, mixer, e) {
        if (zox_has(e, Mixer)) {
            mixer_sum(world, e, stream);
        } else {
            const SoundGain* gain = zox_get(e, SoundGain);
            byte skip = !gain || gain->pass != stream->pass;
            for (int i = 0; i < going_count; i++) {
                skip |= going[i] == e;
            }
            if (skip) {
                continue;
            }
        }
        const float* samples = zox_get(e, SoundStretch)->value;
        for (uint j = 0; samples && j < 2 * mixer_ahead_frames; j++) {
            out[j] += samples[j];
        }
    }
    mix_settle(level, stream);
    const float to = mixer_type_level(zox_getv(mixer, MixerType));
    level->next = (MixerLevelEase) { stream->frame, level->started ?
        sound_ease_to(level->now.level, stream->frame - level->now.frame, to) : (SoundEase) { to, to, 0 } };
    for (uint j = 0; j < mixer_ease_frames; j++) {
        const float at = sound_ease_at(level->next.level, j);
        out[2 * j] *= at;
        out[2 * j + 1] *= at;
    }
    for (uint j = 2 * mixer_ease_frames; j < 2 * mixer_ahead_frames; j++) {
        out[j] *= to;
    }
}

// each mixer the device can play, with the mixers that feed it on the same thread (they're summed first)
void mixer_sum_system(iter* it) {
    zox_sys_on_begin();
    if (mixing_off()) {
        return;
    }
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(MixerOutput);
    zox_sys_out(MixerMuffle);
    zox_sys_out(SoundStretch);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(MixerOutput, output);
        zox_sys_o(MixerMuffle, muffle);
        MixerStream* stream = output->value;
        if (!stream) {
            continue;
        }
        mixer_stream_begin(stream);
        mixer_sum(world, e, stream);
        float* samples = SoundStretch_[i].value;
        mixer_muffle(muffle, stream, samples);
        for (uint j = 0; j < 2 * mixer_ahead_frames; j++) {
            stream->making[j] = mixer_limit(samples[j]);
        }
        mixer_stream_end(stream);
    }
    zox_sys_on_end();
} zoxd_system(mixer_sum_system);
