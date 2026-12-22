// what a sound's or mixer's stretch moves on (com/mixer.c): now as the last used stretch began, next as this one begins
#define mix_settle(state, stream) {\
    if ((state)->pass && (state)->pass == (stream)->used) {\
        (state)->now = (state)->next;\
        (state)->started = 1;\
    }\
    (state)->pass = (stream)->pass;\
}

static inline float sound_ease_at(SoundEase ease, ulong frames) {
    const ulong done = ease.done + frames;
    return done >= mixer_ease_frames ? ease.to : ease.from + (ease.to - ease.from) * done / mixer_ease_frames;
}

// moved on by frames, and easing to a new value from there if it's another
static inline SoundEase sound_ease_to(SoundEase ease, ulong frames, float to) {
    if (to != ease.to) {
        return (SoundEase) { sound_ease_at(ease, frames), to, 0 };
    }
    const ulong done = ease.done + frames;
    ease.done = done < mixer_ease_frames ? (uint) done : mixer_ease_frames;
    return ease;
}

// its value summed over its first frames
static inline double sound_ease_total(SoundEase ease, ulong frames) {
    const double eased = frames < mixer_ease_frames ? frames : mixer_ease_frames;
    return eased * ease.from + (ease.to - ease.from) * eased * (eased - 1) / (2.0 * mixer_ease_frames) +
        (frames - eased) * ease.to;
}

// how far a cursor moves over frames (its speed summed), the same however many stretches it's read in
static inline double sound_ease_sum(SoundEase ease, ulong frames) {
    return sound_ease_total(ease, ease.done + frames) - sound_ease_total(ease, ease.done);
}

static inline SoundCursor sound_cursor_move(SoundCursor cursor, ulong frame) {
    ulong frames = frame - cursor.frame;
    cursor.frame = frame;
    if (cursor.wait >= frames) {
        cursor.wait -= frames;
        return cursor;
    }
    frames -= cursor.wait;
    cursor.wait = 0;
    cursor.position += sound_ease_sum(cursor.speed, frames);
    cursor.speed = sound_ease_to(cursor.speed, frames, cursor.speed.to);
    return cursor;
}

// a cursor's position each sample of its stretch: easing samples, to eased, then a line
static inline uint sound_cursor_easing(const SoundCursor* cursor) {
    return cursor->speed.from != cursor->speed.to && cursor->speed.done < mixer_ease_frames ?
        mixer_ease_frames - cursor->speed.done : 0;
}

static inline double sound_cursor_at(const SoundCursor* cursor, uint frames, uint easing, double eased) {
    return frames < easing ? cursor->position + sound_ease_sum(cursor->speed, frames) :
        eased + (double) (frames - easing) * cursor->speed.to;
}
