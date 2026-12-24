// tst: maths_powers, the pow helpers in fun/pow.c round numbers up to powers of two and roots
//  - next_power_of_two gives the smallest power of two >= n, 0 and 1 as 1
//  - next_power_of_two_root gives the smallest power-of-two root >= sqrt(n)
//  - next_root gives the smallest integer root >= sqrt(n), negatives as 0
//  - run: bash bsh/tst.sh maths_powers

static void zox_tst_maths_powers_check(ecs* world) {
    (void) world;
    zox_tst_check(next_power_of_two(0) == 1, "next_power_of_two(0) is [%i], not 1", next_power_of_two(0));
    zox_tst_check(next_power_of_two(1) == 1, "next_power_of_two(1) is [%i], not 1", next_power_of_two(1));
    zox_tst_check(next_power_of_two(2) == 2, "next_power_of_two(2) is [%i], not 2", next_power_of_two(2));
    zox_tst_check(next_power_of_two(3) == 4, "next_power_of_two(3) is [%i], not 4", next_power_of_two(3));
    zox_tst_check(next_power_of_two(64) == 64, "next_power_of_two(64) is [%i], not 64", next_power_of_two(64));
    zox_tst_check(next_power_of_two(65) == 128, "next_power_of_two(65) is [%i], not 128", next_power_of_two(65));
    zox_tst_check(next_power_of_two(1000) == 1024, "next_power_of_two(1000) is [%i], not 1024", next_power_of_two(1000));

    zox_tst_check(next_power_of_two_root(1) == 1, "next_power_of_two_root(1) is [%i], not 1", next_power_of_two_root(1));
    zox_tst_check(next_power_of_two_root(4) == 2, "next_power_of_two_root(4) is [%i], not 2", next_power_of_two_root(4));
    zox_tst_check(next_power_of_two_root(5) == 4, "next_power_of_two_root(5) is [%i], not 4", next_power_of_two_root(5));
    zox_tst_check(next_power_of_two_root(16) == 4, "next_power_of_two_root(16) is [%i], not 4", next_power_of_two_root(16));
    zox_tst_check(next_power_of_two_root(17) == 8, "next_power_of_two_root(17) is [%i], not 8", next_power_of_two_root(17));
    zox_tst_check(next_power_of_two_root(256) == 16, "next_power_of_two_root(256) is [%i], not 16", next_power_of_two_root(256));

    zox_tst_check(next_root(0) == 0, "next_root(0) is [%i], not 0", next_root(0));
    zox_tst_check(next_root(1) == 1, "next_root(1) is [%i], not 1", next_root(1));
    zox_tst_check(next_root(2) == 2, "next_root(2) is [%i], not 2", next_root(2));
    zox_tst_check(next_root(4) == 2, "next_root(4) is [%i], not 2", next_root(4));
    zox_tst_check(next_root(5) == 3, "next_root(5) is [%i], not 3", next_root(5));
    zox_tst_check(next_root(100) == 10, "next_root(100) is [%i], not 10", next_root(100));
    zox_tst_check(next_root(101) == 11, "next_root(101) is [%i], not 11", next_root(101));
    zox_tst_check(next_root(-3) == 0, "next_root(-3) is [%i], not 0", next_root(-3));
}
