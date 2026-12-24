// tst: color_linear, the sRGB <-> linear pair in fun/oklch.c is the standard one
//  - 0 stays 0 and 1 stays 1, both ways (within 0.0001)
//  - srgb_to_linear(0.5) is 0.2140 within 0.0005
//  - srgb goes to linear and back within 0.0005 over 0 to 1 in 100 steps, and each step rises
//  - run: bash bsh/tst.sh color_linear
static void zox_tst_color_linear_check(ecs* world) {
    (void) world;
    // the ends stay at the ends, both ways
    const float e0 = srgb_to_linear(0.0f), e1 = srgb_to_linear(1.0f);
    zox_tst_check(fabsf(e0) < 0.0001f && fabsf(e1 - 1.0f) < 0.0001f,
        "srgb_to_linear's ends are [%i %i] x10000, wants [0 10000]", (int) (e0 * 10000), (int) (e1 * 10000));
    const float l0 = linear_to_srgb(0.0f), l1 = linear_to_srgb(1.0f);
    zox_tst_check(fabsf(l0) < 0.0001f && fabsf(l1 - 1.0f) < 0.0001f,
        "linear_to_srgb's ends are [%i %i] x10000, wants [0 10000]", (int) (l0 * 10000), (int) (l1 * 10000));
    // the middle: 0.5 srgb is about 0.214 linear
    const float half = srgb_to_linear(0.5f);
    zox_tst_check(fabsf(half - 0.2140f) < 0.0005f,
        "srgb_to_linear(0.5) is [%i] x100000, wants 21400", (int) (half * 100000));
    // round trip and rising steps over 0 to 1 in 100 steps
    int round_ok = 1, rising = 1;
    float prev = -1.0f;
    for (int i = 0; i <= 100; i++) {
        const float x = i / 100.0f;
        const float lin = srgb_to_linear(x);
        if (fabsf(linear_to_srgb(lin) - x) >= 0.0005f) {
            round_ok = 0;
        }
        if (i > 0 && lin <= prev) {
            rising = 0;
        }
        prev = lin;
    }
    zox_tst_check(round_ok, "a round trip is off by 0.0005 or more");
    zox_tst_check(rising, "srgb_to_linear did not rise at every step");
}
