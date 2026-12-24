// tst: maths_fmod, zox_fmod (fun/fmod.c) keeps the sign of x and matches fmod for a fractional divisor
//  - known answers: (7, 3) is 1, (-7, 3) is -1, (7.5, 2) is 1.5, (6, 3) is 0, (5, 0) is 0
//  - fmod(x, 2.5) over x from -10 to 10 in 200 steps, within 1e-9
//  - run: bash bsh/tst.sh maths_fmod
static void zox_tst_maths_fmod_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_fmod(7, 3) == 1, "zox_fmod(7, 3) is [%f], expected 1", zox_fmod(7, 3));
    zox_tst_check(zox_fmod(-7, 3) == -1, "zox_fmod(-7, 3) is [%f], expected -1", zox_fmod(-7, 3));
    zox_tst_check(zox_fmod(7.5, 2) == 1.5, "zox_fmod(7.5, 2) is [%f], expected 1.5", zox_fmod(7.5, 2));
    zox_tst_check(zox_fmod(6, 3) == 0, "zox_fmod(6, 3) is [%f], expected 0", zox_fmod(6, 3));
    zox_tst_check(zox_fmod(5, 0) == 0, "zox_fmod(5, 0) is [%f], expected 0", zox_fmod(5, 0));
    int bad = 0;
    for (int i = 0; i <= 200; i++) {
        const double x = -10.0 + i * 0.1;
        const double got = zox_fmod(x, 2.5), want = fmod(x, 2.5);
        if (!(fabs(got - want) <= 1e-9)) {
            bad++;
        }
    }
    zox_tst_check(bad == 0, "[%i] of 201 fmod(x, 2.5) samples differ by more than 1e-9", bad);
}
