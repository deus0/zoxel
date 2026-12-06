// Seed 1's first and last table bytes, then the next two xorshift draws.
static void zox_tst_noise_seed_check(ecs* world) {
    (void) world;
    set_noise_seed(2);
    set_noise_seed(1);
    zox_tst_check(values[0] == 33 && values[511] == 190, "seed 1 noise table changed");
    const uint range = (uint) RAND_MAX + 1;
    const int after_fill = zox_rand();
    zox_tst_check(after_fill == (int) (1308095377u % range), "noise fill changed the random stream");
    set_noise_seed(1);
    const int after_repeat = zox_rand();
    zox_tst_check(after_repeat == (int) (3275014195u % range), "repeated noise seed restarted the stream");
}
