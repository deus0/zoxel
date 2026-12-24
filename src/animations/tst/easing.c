// tst: easing_curves, tween curves (dat/ease.c) map t 0 to 1 to 0 to 1
//  - every ease gives 0 at t 0 and 1 at t 1
//  - at t 0.5 linear is 0.5, out 0.875, in_out 0.5; out_back overshoots 1, in_back dips under 0
//  - linear, out and in_out stay in 0 to 1 and never go back over 100 steps; zox_ease_between maps a part of a to b
static void zox_tst_easing_curves_check(ecs* world) {
    (void) world;
    // every ease: 0 at t 0 and 1 at t 1
    for (byte ease = zox_ease_linear; ease <= zox_ease_in_out; ease++) {
        zox_tst_check(fabsf(zox_ease(ease, 0)) < 0.0001f, "ease %i gives [%i]e-4 at t 0, not 0",
            ease, (int)(fabsf(zox_ease(ease, 0)) * 10000));
        zox_tst_check(fabsf(zox_ease(ease, 1) - 1) < 0.0001f, "ease %i gives [%i]e-4 at t 1, not 1",
            ease, (int)((zox_ease(ease, 1) - 1) * 10000));
    }
    // known midpoints
    zox_tst_check(fabsf(zox_ease(zox_ease_linear, 0.5f) - 0.5f) < 0.0001f, "linear at 0.5 is not 0.5");
    zox_tst_check(fabsf(zox_ease(zox_ease_out, 0.5f) - 0.875f) < 0.0001f, "out at 0.5 is not 0.875");
    zox_tst_check(fabsf(zox_ease(zox_ease_in_out, 0.5f) - 0.5f) < 0.0001f, "in_out at 0.5 is not 0.5");
    // 100 steps from 0 to 1, per ease so the back checks don't mix
    float last[5];
    for (byte ease = 0; ease < 5; ease++) last[ease] = 0;
    int overshoot = 0, undershoot = 0, out_of_range = 0, went_back = 0;
    for (int i = 0; i <= 100; i++) {
        const float t = (float) i / 100;
        for (byte ease = zox_ease_linear; ease <= zox_ease_in_out; ease++) {
            const float v = zox_ease(ease, t);
            if (v > 1) overshoot++;
            if (v < 0) undershoot++;
            if (ease != zox_ease_out_back && ease != zox_ease_in_back && (v < 0 || v > 1)) out_of_range++;
            if (ease != zox_ease_out_back && ease != zox_ease_in_back && v < last[ease]) went_back++;
            last[ease] = v;
        }
    }
    zox_tst_check(overshoot > 0, "out_back never went over 1");
    zox_tst_check(undershoot > 0, "in_back never went under 0");
    zox_tst_check(out_of_range == 0, "linear, out or in_out left 0 to 1 [%i] times", out_of_range);
    zox_tst_check(went_back == 0, "linear, out or in_out went back [%i] times", went_back);
    // zox_ease_between linear 10 to 20
    zox_tst_check(fabsf(zox_ease_between(zox_ease_linear, 10, 20, 15) - 0.5f) < 0.0001f,
        "ease_between at the middle is not 0.5");
    zox_tst_check(zox_ease_between(zox_ease_linear, 10, 20, 5) == 0, "ease_between below a is not 0");
    zox_tst_check(zox_ease_between(zox_ease_linear, 10, 20, 25) == 1, "ease_between above b is not 1");
}

static byte zox_tst_easing_curves_ready(ecs* world) {
    (void) world;
    return 1;
}
