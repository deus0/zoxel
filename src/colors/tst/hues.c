// tst: color_hues, hue_wrap and hue_toward (fun/oklch.c) keep a hue on the wheel
//  - hue_wrap brings any degrees to 0 to 360: 370 is 10, -10 is 350, 360 is 0, 725 is 5, 90 stays 90
//  - hue_toward moves a hue to its target the short way, by at most amount degrees:
//    (350, 10, 5) is 355, (350, 10, 30) is 10, (10, 350, 5) is 5, (90, 90, 5) is 90
//  - run: bash bsh/tst.sh color_hues
static void zox_tst_color_hues_check(ecs* world) {
    (void) world;
    // hue_wrap: every input lands within 0.01 of its hue on the wheel
    const float wrap_ins[] = { 370, -10, 360, 725, 90 };
    const float wrap_wants[] = { 10, 350, 0, 5, 90 };
    for (int i = 0; i < 5; i++) {
        const float got = hue_wrap(wrap_ins[i]);
        zox_tst_check(fabsf(got - wrap_wants[i]) <= 0.01f, "hue_wrap(%f) is %f, wants %f",
            wrap_ins[i], got, wrap_wants[i]);
    }
    // hue_toward: the short way round, never past the target when it is within amount
    zox_tst_check(fabsf(hue_toward(350, 10, 5) - 355) <= 0.01f, "hue_toward(350, 10, 5) is %f, wants 355",
        hue_toward(350, 10, 5));
    zox_tst_check(fabsf(hue_toward(350, 10, 30) - 10) <= 0.01f, "hue_toward(350, 10, 30) is %f, wants 10",
        hue_toward(350, 10, 30));
    zox_tst_check(fabsf(hue_toward(10, 350, 5) - 5) <= 0.01f, "hue_toward(10, 350, 5) is %f, wants 5",
        hue_toward(10, 350, 5));
    zox_tst_check(fabsf(hue_toward(90, 90, 5) - 90) <= 0.01f, "hue_toward(90, 90, 5) is %f, wants 90",
        hue_toward(90, 90, 5));
}
