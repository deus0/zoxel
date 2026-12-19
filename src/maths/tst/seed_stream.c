// tst: maths_seed_stream, seeded streams (fun/seed.c) draw the same values from the same seed, others from another
//  - two streams of one seed and salt draw the same 256 values; another seed or salt draws different ones
//  - seed_next_range stays in min to max (exclusive) and reaches both ends; an empty range gives its min
//  - seed_next_shuffle keeps every value once, the same order for the same seed, another for another seed
static void zox_tst_seed_stream_check(ecs* world) {
    (void) world;
    uint a = seed_stream(4321, 1), b = seed_stream(4321, 1), c = seed_stream(4322, 1), d = seed_stream(4321, 2);
    int same = 0, other_seed = 0, other_salt = 0;
    for (int i = 0; i < 256; i++) {
        const uint va = seed_next(&a);
        same += va == seed_next(&b);
        other_seed += va == seed_next(&c);
        other_salt += va == seed_next(&d);
    }
    zox_tst_check(same == 256, "one seed drew [%i] of 256 values the same", same);
    zox_tst_check(other_seed < 4, "another seed drew [%i] of 256 values the same", other_seed);
    zox_tst_check(other_salt < 4, "another salt drew [%i] of 256 values the same", other_salt);
    uint s = seed_stream(7, 0);
    int low = 100, high = -100;
    for (int i = 0; i < 1000; i++) {
        const int v = seed_next_range(&s, -3, 4);
        low = v < low ? v : low;
        high = v > high ? v : high;
    }
    zox_tst_check(low == -3 && high == 3, "seed_next_range(-3, 4) drew [%i] to [%i], not -3 to 3", low, high);
    zox_tst_check(seed_next_range(&s, 5, 5) == 5, "an empty range didn't give its min");
    byte order_a[16], order_b[16], order_c[16];
    for (byte i = 0; i < 16; i++) {
        order_a[i] = order_b[i] = order_c[i] = i;
    }
    uint sa = seed_stream(99, 3), sb = seed_stream(99, 3), sc = seed_stream(100, 3);
    seed_next_shuffle(&sa, order_a, 16);
    seed_next_shuffle(&sb, order_b, 16);
    seed_next_shuffle(&sc, order_c, 16);
    int seen = 0, moved = 0;
    for (byte i = 0; i < 16; i++) {
        seen |= 1 << order_a[i];
        moved += order_a[i] != order_c[i];
    }
    zox_tst_check(seen == 0xFFFF, "a shuffle lost or doubled a value");
    zox_tst_check(!memcmp(order_a, order_b, 16), "one seed shuffled two orders");
    zox_tst_check(moved, "another seed shuffled the same order");
}

#define zox_tst_seed_of_pinned_ore 195326411ll
#define zox_tst_seed_of_pinned_dirt 442596286ll

// tst: maths_seed_of, a generator's seed from its realm's and its key: the same for the same, another for another,
//  and its values pinned (a change reseeds every realm: doc/engine/seeds.md)
static void zox_tst_seed_of_check(ecs* world) {
    (void) world;
    const lint ore = seed_of(42, "ore", 0);
    zox_tst_check(ore == seed_of(42, "ore", 0), "the same key gave another seed");
    zox_tst_check(ore != seed_of(42, "ore", 1) && ore != seed_of(43, "ore", 0) && ore != seed_of(42, "dirt", 0),
        "another index, realm or key gave the same seed");
    zox_tst_check(ore >= 0 && seed_of(-7, "dirt", 3) >= 0, "a seed below 0");
    zox_tst_check(ore == zox_tst_seed_of_pinned_ore && seed_of(5000, "dirt", 0) == zox_tst_seed_of_pinned_dirt,
        "seed_of's values changed: every realm would reseed");
}
