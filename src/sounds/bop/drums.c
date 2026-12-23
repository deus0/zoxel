// Drums, a battle song's beat (musics/dat/song_styles.c): struck once, each its own decay
//  - small speakers lose a kick's low end, its click and the fall into it carry it there

// noise with its low end gone: what changed since the sample before
static inline float drum_hiss(float time) {
    return 0.6f * (ambient_noise(time) - ambient_noise(time + 1.0f / sound_sample_rate));
}

// a skin's pitch, starting drop times higher over its note and falling at rate, as its sine
static inline float drum_skin(float time, float frequency, float drop, float rate) {
    return sinf(2 * M_PI * frequency * (time + drop * (1 - expf(-time * rate)) / rate));
}

// driven a little, so its body has overtones to hear it by
float kick_sound(float time, float frequency) {
    const float body = tanhf(2.2f * drum_skin(time, frequency, 5, 40) * expf(-time * 10));
    return body + 0.5f * impact_noise(time, 5000, 0.9f) * expf(-time * 130);
}

// its skin, and the wires rattling under it
float snare_sound(float time, float frequency) {
    const float skin = 0.7f * drum_skin(time, frequency, 0.6f, 50) * expf(-time * 24);
    const float wires = impact_noise(time, 12000, 1.7f) + 0.5f * drum_hiss(time);
    return skin + wires * (0.75f * expf(-time * 17) + 0.5f * expf(-time * 70));
}

float hat_sound(float time, float frequency) {
    (void) frequency;
    return drum_hiss(time) * expf(-time * 50);
}

float tom_sound(float time, float frequency) {
    const float skin = tanhf(1.5f * drum_skin(time, frequency, 0.9f, 22) * expf(-time * 8));
    return skin + 0.3f * impact_noise(time, 3500, 2.3f) * expf(-time * 60);
}

float crash_sound(float time, float frequency) {
    const float ring = 0.15f * sinf(2 * M_PI * frequency * time) * sinf(2 * M_PI * frequency * 1.483f * time);
    return (drum_hiss(time) + 0.5f * impact_noise(time, 14000, 3.1f) + ring) * (0.7f * expf(-time * 2.6f) + 0.5f * expf(-time * 18));
}
