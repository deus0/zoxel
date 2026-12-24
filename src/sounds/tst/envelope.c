// tst: sound_envelope, the attack and dampen curve over a sound's time (wav/envelop.c)
//  - the attack ramps 0 to 1 over the attack time, the body holds 1 until the dampen time
//  - the dampen falls from 1 at the dampen time to 0 at the total time, to the power of 4
//  - over 100 steps from 0 to the total time the envelope stays within 0 to 1
//  - run: bash bsh/tst.sh sound_envelope
static byte zox_tst_sound_envelope_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_sound_envelope_check(ecs* world) {
    (void) world;
    const float total = 1.0f, attack = 0.1f, dampen = 0.6f;
    const float start = envelope(0, total, attack, dampen);
    zox_tst_check(fabsf(start) < 0.001f, "at time 0 the envelope is [%.3f], not 0", start);
    const float ramp = envelope(0.05f, total, attack, dampen);
    zox_tst_check(fabsf(ramp - 0.5f) < 0.001f, "at time 0.05 the envelope is [%.3f], not 0.5", ramp);
    const float body = envelope(0.3f, total, attack, dampen);
    zox_tst_check(fabsf(body - 1.0f) < 0.001f, "at time 0.3 the envelope is [%.3f], not 1", body);
    const float fall = envelope(0.8f, total, attack, dampen);
    zox_tst_check(fabsf(fall - 0.0625f) < 0.001f, "at time 0.8 the envelope is [%.4f], not 0.0625", fall);
    const float end = envelope(1.0f, total, attack, dampen);
    zox_tst_check(fabsf(end) < 0.001f, "at time 1 the envelope is [%.3f], not 0", end);
    int below = 0, above = 0;
    for (int i = 0; i <= 100; i++) {
        const float v = envelope(i / 100.0f, total, attack, dampen);
        below += v < -0.001f;
        above += v > 1.001f;
    }
    zox_tst_check(below == 0, "the envelope went below 0 over [%i] of 100 steps", below);
    zox_tst_check(above == 0, "the envelope went above 1 over [%i] of 100 steps", above);
}
