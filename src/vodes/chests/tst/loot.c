// tst: chest_loot, a chest's loot from its seed (fun/open.c chest_loot_roll, chest_seed), pure
//  - 256 chests (blocks either side of 0): the same block rolls the same loot; 2 to 5 items, each a kind, a quantity
//    of 1 to 4 (a hat 1); every kind rolled; other blocks other loot (of 64 beside the first, none all the same)
//  - run: bash bsh/tst.sh chest_loot
static byte zox_tst_chest_loot_ready(ecs* world) {
    (void) world;
    return 1;
}

static inline byte zox_tst_chest_loot_equal(const ChestLoot* a, const ChestLoot* b) {
    if (a->count != b->count) {
        return 0;
    }
    for (byte i = 0; i < a->count; i++) {
        if (a->kinds[i] != b->kinds[i] || a->quantities[i] != b->quantities[i] || a->picks[i] != b->picks[i]) {
            return 0;
        }
    }
    return 1;
}

static void zox_tst_chest_loot_check(ecs* world) {
    (void) world;
    int unequal = 0, bad = 0, kinds[3] = { 0 };
    ChestLoot a, b;
    for (int i = 0; i < 256; i++) {
        const int3 block = { i * 37 - 4000, (i % 9) - 5, 2000 - i * 53 };
        chest_loot_roll(chest_seed(666, block), &a);
        chest_loot_roll(chest_seed(666, block), &b);
        unequal += !zox_tst_chest_loot_equal(&a, &b);
        bad += a.count < chest_loot_min || a.count > chest_loot_max;
        for (byte k = 0; k < a.count; k++) {
            bad += a.kinds[k] > chest_loot_hat || a.quantities[k] < 1 || a.quantities[k] > 4 ||
                (a.kinds[k] == chest_loot_hat && a.quantities[k] != 1);
            kinds[a.kinds[k] <= chest_loot_hat ? a.kinds[k] : 0]++;
        }
    }
    zox_log("[tst] [metric] chest_loot 256 chests: consumables [%i] blocks [%i] hats [%i]", kinds[0], kinds[1], kinds[2]);
    zox_tst_check(!unequal, "[%i] chests rolled different loot twice", unequal);
    zox_tst_check(!bad, "[%i] rolls out of their ranges", bad);
    zox_tst_check(kinds[0] && kinds[1] && kinds[2], "a kind was never rolled");
    chest_loot_roll(chest_seed(666, int3_zero), &a);
    int same = 0;
    for (int i = 1; i <= 64; i++) {
        chest_loot_roll(chest_seed(666, (int3) { i, 0, 0 }), &b);
        same += zox_tst_chest_loot_equal(&a, &b);
    }
    zox_tst_check(!same, "[%i] of 64 other chests rolled the first's loot", same);
    chest_loot_roll(chest_seed(667, int3_zero), &b);
    zox_tst_check(!zox_tst_chest_loot_equal(&a, &b), "another realm's seed rolled the same loot");
}
