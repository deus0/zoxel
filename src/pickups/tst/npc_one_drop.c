// tst: npc_one_drop, drop_pick (sys/drops.c), the one item an npc drops: picked by its rarity, weight 8 - rarity
//  level, rolled from the character's seed, never zox_rand
//  - one item, whatever its rarity: it is the only pick
//  - over 200 seeds the common one is picked more than the rare one, whichever comes first, the rare one at times
//  - run: bash bsh/tst.sh npc_one_drop

static byte zox_tst_npc_one_drop_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_npc_one_drop_check(ecs* world) {
    (void) world;
    // one item is always that one, whatever its rarity
    const byte one[] = { 0, 1, 4 };
    for (uint i = 0; i < 3; i++) {
        const uint pick = drop_pick(&one[i], 1, i + 1);
        zox_tst_check(pick == 0, "one item of rarity [%i] picked [%i]", (int) one[i], (int) pick);
    }
    // the common one more than the rare one, whichever comes first
    const byte two[] = { 0, 4, 0 };
    uint first = 0, second = 0;
    for (uint seed = 1; seed <= 200; seed++) {
        first += drop_pick(two, 2, seed) == 0;
        second += drop_pick(two + 1, 2, seed) == 1;
    }
    zox_tst_check(first > 100 && first < 200, "the common one first, picked [%i] of 200", (int) first);
    zox_tst_check(second > 100 && second < 200, "the common one second, picked [%i] of 200", (int) second);
}

void zox_tsts_npc_one_drop(ecs* world) {
    (void) world;
    zox_tst_add("npc_one_drop", zox_tst_npc_one_drop_ready, zox_tst_npc_one_drop_check, 10);
}
