static inline float float_div(float v, float d) {
    if (!d) {
        return v;
    }
    return v / d;
}

static inline float float_abs(const float input) {
    return (input < 0) ? -input : input;
}

static inline float absf(const float input) {
    return (input < 0) ? -input : input;
}

static inline float float_sign(const float input) {
    if (input < 0) return -1;
    else if (input > 0) return 1;
    else return 0;
}

static inline float float_lerp(float a, float b, float t) {
    return (1 - t) * a + t * b;
}

static inline float float_max(float a, float b) {
    if (a > b) return a;
    else return b;
}

static inline float float_min(float a, float b) {
    if (a < b) return a;
    else return b;
}

// t clamped to 0..1, eased in and out (smoothstep)
static inline float float_smoothstep(float t) {
    t = t < 0 ? 0 : (t > 1 ? 1 : t);
    return t * t * (3 - 2 * t);
}

static inline float frand_range(float a, float b) {
    return a + ((float)zox_rand() / (float)RAND_MAX) * (b - a);
}
