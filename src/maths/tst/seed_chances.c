// tst: maths_seed_chances, seeded chances and float ranges (fun/seed.c) keep their odds
//  - seed_next_chance over 10000 draws: percent 0 never, 100 always, 25 between 2300 and 2700 times
//  - seed_rangef over seeds 0 to 999: always in range, the same seed gives the same, ends reached
//  - run: bash bsh/tst.sh maths_seed_chances
static void zox_tst_maths_seed_chances_check(ecs* world) {
    (void) world;
    uint state = seed_stream(4321, 1);
    int hits0 = 0, hits100 = 0, hits25 = 0;
    for (int i = 0; i < 10000; i++) {
        hits0 += seed_next_chance(&state, 0);
        hits100 += seed_next_chance(&state, 100);
        hits25 += seed_next_chance(&state, 25);
    }
    zox_tst_check(hits0 == 0, "a 0 percent chance hit [%i] of 10000", hits0);
    zox_tst_check(hits100 == 10000, "a 100 percent chance hit [%i] of 10000", hits100);
    zox_tst_check(hits25 >= 2301 && hits25 <= 2700, "a 25 percent chance hit [%i] of 10000, not 2300 to 2700", hits25);
    // seed_rangef: same seed twice gives the same, always from 2 to 5, the low end under 2.1, the high over 4.9
    int out_of_range = 0, differs = 0, saw_low = 0, saw_high = 0;
    float low = 100, high = -100;
    for (uint seed = 0; seed < 1000; seed++) {
        const float a = seed_rangef(seed, 2, 5);
        const float b = seed_rangef(seed, 2, 5);
        differs += a != b;
        out_of_range += a < 2 || a > 5;
        low = a < low ? a : low;
        high = a > high ? a : high;
        saw_low += a < 2.1f;
        saw_high += a > 4.9f;
    }
    zox_tst_check(!differs, "the same seed gave another float [%i] times", differs);
    zox_tst_check(!out_of_range, "seed_rangef left its range [%i] times", out_of_range);
    zox_tst_check(saw_low, "no seed drew under 2.1, low end is [%f]", low);
    zox_tst_check(saw_high, "no seed drew over 4.9, high end is [%f]", high);
}
