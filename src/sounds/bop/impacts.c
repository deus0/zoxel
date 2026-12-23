// Impacts: hits that land on bodies, and swings through the air
//  - soft, not sharp: noise smoothed (sample and hold, blended) so it's muffled, not a hiss
//  - an impact: a body thump falling in pitch, a dull smack, and a short slap of muffled noise
//  - a whoosh: muffled noise that brightens then dulls, the swing's air
//  - small speakers lose the thump (under ~150hz), the smack and slap carry it there

// noise held and blended at a rate, the slower the rate the duller it sounds (keyed by its step, so
//  the rate must stay the same through a sound, a changing one keyed differently every sample: white noise)
static inline float impact_noise(float time, float rate, float key) {
    const float x = time * rate;
    const float i = floorf(x);
    const float t = x - i;
    const float a = ambient_noise(i * 0.0137f + key);
    const float b = ambient_noise((i + 1) * 0.0137f + key);
    return a + (b - a) * t * t * (3 - 2 * t);
}

// flesh on flesh: frequency is the body's thump (around 90 to 130hz)
float impact_sound(float time, float frequency) {
    // the thump starts higher and falls, like a hit body
    const float drop = 1.6f;
    const float drop_rate = 35;
    const float phase = 2 * M_PI * frequency * (time + drop * (1 - expf(-time * drop_rate)) / drop_rate);
    const float thump = 0.6f * sinf(phase) * expf(-time * 16);
    // a dull smack, not harmonic, what small speakers hear of it
    const float smack = 1.0f * sinf(2 * M_PI * frequency * 2.4f * time + 0.3f * sinf(phase)) * expf(-time * 18);
    // a slap of muffled noise, over in a few hundredths of a second
    const float slap = 1.0f * impact_noise(time, 2400, 0.3f) * expf(-time * 40);
    return thump + smack + slap;
}

// a swing through the air: wind rushing past, airy noise and a soft rising howl peaking mid swing, a dull body under it
float whoosh_sound(float time, float frequency) {
    const float swell = sinf(fminf(1, time * 4) * M_PI);
    const float dull = impact_noise(time, frequency * 8, 0.7f);
    const float rush = impact_noise(time, frequency * 20, 2.7f) * swell * 0.8f;
    const float body = dull * (1 - 0.4f * swell);
    const float howl = 0.2f * sinf(2 * M_PI * frequency * (1.5f + 0.5f * swell) * time) * swell;
    return rush + body + howl;
}

// Materials: what a hit sounds like by what it hits (hit_sounds in fun/effects.c, doc/sounds.md)
//  - first drafts by Moss, the pitch sweeps fixed (a sweep's phase is its pitch's integral)

// stone, a dry hard knock: a short click and three inharmonic rings that die fast
float knock_sound(float time, float frequency) {
    const float click = 1.2f * impact_noise(time, 4000, 0.1f) * expf(-time * 45);
    const float r1 = sinf(2 * M_PI * frequency * time) * expf(-time * 22);
    const float r2 = 0.8f * sinf(2 * M_PI * frequency * 2.3f * time) * expf(-time * 28);
    const float r3 = 0.5f * sinf(2 * M_PI * frequency * 3.9f * time) * expf(-time * 36);
    return click + r1 + r2 + r3;
}

// dirt, a soft dull thud: a low body falling in pitch and dull noise
float thud_sound(float time, float frequency) {
    const float drop = 1.2f, drop_rate = 25;
    const float phase = 2 * M_PI * frequency * (time + drop * (1 - expf(-time * drop_rate)) / drop_rate);
    const float body = sinf(phase) * expf(-time * 14);
    const float dull = 0.8f * impact_noise(time, frequency * 3, 0.5f) * expf(-time * 12);
    return body + dull;
}

// sand, a grainy crunch: muffled noise broken into grains by a slower noise
float crunch_sound(float time, float frequency) {
    const float gate = fminf(1, fmaxf(0, impact_noise(time, frequency * 0.6f, 0.2f) + 0.35f));
    const float noise = impact_noise(time, frequency * 8, 0.8f);
    return noise * gate * gate * 3 * expf(-time * 15) + 0.3f * sinf(2 * M_PI * frequency * time) * expf(-time * 25);
}

// wood, a hollow tock: a body ringing at its note and 2.76 times it, a tiny click at the start
float tock_sound(float time, float frequency) {
    const float click = 0.5f * impact_noise(time, 5000, 1.3f) * expf(-time * 60);
    const float r1 = 0.8f * sinf(2 * M_PI * frequency * time) * expf(-time * 18);
    const float r2 = 0.45f * sinf(2 * M_PI * frequency * 2.76f * time) * expf(-time * 24);
    return click + r1 + r2;
}

// slime, a wet squelch: a bubble's pitch rising fast, wobbling, over dull noise
float squelch_sound(float time, float frequency) {
    const float rise = 5;
    const float phase = 2 * M_PI * frequency * (time + rise * time * time) + 0.4f * sinf(2 * M_PI * 18 * time);
    const float bubble = sinf(phase) * expf(-time * 12);
    const float wet = 0.5f * impact_noise(time, frequency * 2, 2.1f) * expf(-time * 10);
    return bubble + wet;
}

// leaves (and plants), a soft rustle: noise that swells and fades
float rustle_sound(float time, float frequency) {
    const float swell = sinf(fminf(1, time / 0.22f) * M_PI);
    const float leaves = impact_noise(time, frequency * 14, 3.7f);
    const float twigs = 0.5f * impact_noise(time, frequency * 5, 1.1f);
    return (leaves + twigs) * swell;
}

// a ghost, an airy hollow breath: muffled breath and a hollow whistle (noise in a band at its note) swelling and fading,
//  a soft high shimmer wavering over it
float ethereal_sound(float time, float frequency) {
    const float swell = sinf(fminf(1, time / 0.2f) * M_PI);
    const float breath = 0.5f * impact_noise(time, frequency * 6, 4.1f);
    const float hollow = impact_noise(time, frequency * 0.5f, 5.3f) * sinf(2 * M_PI * frequency * time);
    const float shimmer = 0.2f * sinf(2 * M_PI * frequency * 4.02f * time) * (0.6f + 0.4f * sinf(2 * M_PI * 9 * time));
    return (breath + hollow + shimmer) * swell;
}

// Doors (vodes/doors)

// a door opening, a hinge's creak: stick and slip, a buzz at frequency gliding up and wavering, its loudness rough,
//  through a hollow wooden ring
float creak_sound(float time, float frequency) {
    const float glide = 0.8f, waver = 0.04f;
    const float phase = frequency * (time + glide * time * time) + waver * frequency * sinf(2 * M_PI * 5 * time) / (2 * M_PI * 5);
    const float buzz = 2 * (phase - floorf(phase)) - 1;
    const float rough = 0.55f + 0.45f * impact_noise(time, 40, 4.3f);
    const float ring = 0.3f * sinf(2 * M_PI * frequency * 2.76f * time) * rough;
    return (0.6f * buzz + ring) * rough;
}

// a door closing: a heavy wooden thump at frequency, falling a little, and the latch's click over it
float shut_sound(float time, float frequency) {
    const float drop = 0.5f, drop_rate = 20;
    const float phase = 2 * M_PI * frequency * (time + drop * (1 - expf(-time * drop_rate)) / drop_rate);
    const float body = sinf(phase) * expf(-time * 11);
    const float wood = 0.5f * sinf(2 * M_PI * frequency * 2.76f * time) * expf(-time * 20);
    const float slap = 0.7f * impact_noise(time, 2600, 5.1f) * expf(-time * 50);
    const float latch_time = time - 0.05f;
    const float latch = latch_time > 0 ? 0.5f * impact_noise(latch_time, 6000, 6.7f) * expf(-latch_time * 90) : 0;
    return body + wood + slap + latch;
}

// a coin's clink: a small metal plate's inharmonic partials over frequency, ringing out fast (the higher the faster),
//  a bright tick as it's struck, and a softer second strike as it settles against another
static inline float clink_strike(float time, float frequency) {
    static const float ratios[] = { 1.0f, 2.76f, 5.40f, 8.93f };
    static const float amplitudes[] = { 1.0f, 0.6f, 0.35f, 0.2f };
    float value = 0;
    for (int i = 0; i < 4; i++) {
        value += amplitudes[i] * sinf(2 * M_PI * frequency * ratios[i] * time) * expf(-time * (14 + 9 * i));
    }
    return value + 0.5f * impact_noise(time, 7000, 3.7f) * expf(-time * 160);
}

float clink_sound(float time, float frequency) {
    const float again = time - 0.07f;
    return clink_strike(time, frequency) + (again > 0 ? 0.45f * clink_strike(again, frequency * 1.06f) : 0);
}

// a gulp: a swallow's low bloop, its pitch rising as the throat closes (a bubble's, slower than slime's), and a soft
//  wet click as it starts
float gulp_sound(float time, float frequency) {
    const float rise = 0.9f, rate = 14;
    const float phase = 2 * M_PI * frequency * (time + rise * (time - (1 - expf(-time * rate)) / rate));
    const float bloop = (sinf(phase) + 0.3f * sinf(2 * phase)) * expf(-time * 9);
    const float click = 0.3f * impact_noise(time, 1800, 4.9f) * expf(-time * 90);
    return bloop + click;
}

// Things breaking apart (smashed blocks): a first crack, then bits of them, when and how high each picked by the note's
//  frequency, so another note, or another take of its instrument, breaks another way

// a bit's own roll, 0 to 1
static inline float smash_roll(float frequency, int bit, int salt) {
    return 0.5f + 0.5f * ambient_noise(frequency * 0.731f + bit * 3.17f + salt * 11.3f);
}

// wood: a hard crack over a hollow body, then splinters snapping, fewer as it goes
float smash_wood_sound(float time, float frequency) {
    const float crack = 1.3f * impact_noise(time, 3600, frequency) * expf(-time * 38);
    const float body = (0.9f * sinf(2 * M_PI * frequency * time) + 0.5f * sinf(2 * M_PI * frequency * 2.76f * time)) * expf(-time * 15);
    float bits = 0;
    for (int i = 0; i < 7; i++) {
        const float after = time - 0.02f - 0.3f * i / 7 - 0.05f * smash_roll(frequency, i, 0);
        if (after > 0) {
            const float high = frequency * (3 + 4 * smash_roll(frequency, i, 1));
            bits += (0.6f * impact_noise(after, high * 6, i + frequency) + 0.5f * sinf(2 * M_PI * high * after)) *
                expf(-after * 70) * (0.8f - 0.08f * i);
        }
    }
    return crack + body + bits;
}

// clay: a dry knock, then shards ringing high and short as they scatter
float smash_clay_sound(float time, float frequency) {
    const float crack = 1.1f * impact_noise(time, 6500, frequency) * expf(-time * 55);
    const float body = 0.7f * sinf(2 * M_PI * frequency * 2 * time) * expf(-time * 26);
    float bits = 0;
    for (int i = 0; i < 10; i++) {
        const float after = time - 0.012f - 0.36f * i / 10 - 0.04f * smash_roll(frequency, i, 0);
        if (after > 0) {
            const float high = frequency * (7 + 9 * smash_roll(frequency, i, 1));
            bits += (sinf(2 * M_PI * high * after) + 0.5f * sinf(2 * M_PI * high * 1.59f * after)) * expf(-after * 45) *
                (0.55f - 0.045f * i);
        }
    }
    return crack + body + bits;
}
