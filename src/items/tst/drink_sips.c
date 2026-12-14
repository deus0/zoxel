// tst: drink_sips, a potion drunk a sip at a time (consumables/eve/drink.c item_sip, a drink swing's marks)
//  - a user hurt (health 1 of 100), a stack of 2 potions restoring 9 (ItemDrink), its realm stat's colour a green
//  - each of its 3 sips restores 3, the first uses one up (2 to 1), each a gulp and 8 particles in the stat's colour
//  - its last mark (lowered): a glassy clink, nothing restored; its level after each: 2/3, 1/3, 0, then full again
//    for the one left, empty with none
//  - run: bash bsh/tst.sh drink_sips
static int zox_tst_drink_count(ecs* world, byte instrument) {
    int count = 0;
    zox_each_begin(InstrumentType);
        count += zox_getv(e, InstrumentType) == instrument;
    zox_each_end();
    return count;
}

static int zox_tst_drink_particles(ecs* world, color c) {
    int count = 0;
    zox_each_begin(Particle3D);
        count += zox_has(e, Color) && color_equals(zox_getv(e, Color), c);
    zox_each_end();
    return count;
}

static byte zox_tst_drink_sips_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_drink_sips_check(ecs* world) {
    const color_rgb green = { 40, 200, 90 };
    const entity realm_stat = zox_prefab_from_parent(world, prefab_stat_state);
    zox_setv(realm_stat, ColorRGB, green);
    const entity user = zox_new();
    zox_setv(user, Position3D, float3_zero);
    const entity stat = spawn_stat_state(world, user, realm_stat, 1, 100);
    const entity item = zox_new();
    zox_add(item, ItemDrink);
    zox_setv(item, Quantity, 2);
    zox_setv(item, ConsumeValue, 9);
    zox_link(world, item, ConsumeStat, realm_stat);
    nosounds = 0;
    const byte marks = swings[zox_swing_drink].marks_count;
    const int gulps = zox_tst_drink_count(world, instrument_gulp), clinks = zox_tst_drink_count(world, instrument_clink);
    const color c = { green.r, green.g, green.b, 255 };
    zox_tst_check(marks == 4, "a drink swing has [%i] marks, not 3 sips and a lowering", marks);
    for (byte mark = 1; mark <= marks; mark++) {
        item_sip(world, item, user, mark, marks);
        const float health = zox_getv(stat, StatValue);
        const float expected = 1 + 3 * byte_min(mark, marks - 1);
        zox_log("[tst] [metric] drink_sips mark [%i]: health [%.1f] potions [%i] gulps [%i] particles [%i]", mark, health,
            zox_getv(item, Quantity), zox_tst_drink_count(world, instrument_gulp) - gulps, zox_tst_drink_particles(world, c));
        zox_tst_check(fabsf(health - expected) < 0.01f, "after mark [%i] health is [%.1f], not [%.1f]", mark, health, expected);
        zox_tst_check(zox_getv(item, Quantity) == 1, "after mark [%i] [%i] potions left, not 1", mark, zox_getv(item, Quantity));
    }
    zox_tst_check(zox_tst_drink_count(world, instrument_gulp) - gulps == 3, "[%i] gulps, not 3",
        zox_tst_drink_count(world, instrument_gulp) - gulps);
    zox_tst_check(zox_tst_drink_count(world, instrument_clink) - clinks == 1, "[%i] clinks as it's lowered, not 1",
        zox_tst_drink_count(world, instrument_clink) - clinks);
    zox_tst_check(zox_tst_drink_particles(world, c) == 24, "[%i] particles in the stat's colour, not 24",
        zox_tst_drink_particles(world, c));
    const float levels[4] = { drink_level(1, 4, 1), drink_level(2, 4, 1), drink_level(3, 4, 1), drink_level(4, 4, 1) };
    zox_tst_check(fabsf(levels[0] - 2 / 3.0f) < 0.01f && fabsf(levels[1] - 1 / 3.0f) < 0.01f && levels[2] == 0 &&
        levels[3] == 1, "its levels [%.2f %.2f %.2f %.2f], not 2/3 1/3 0 1", levels[0], levels[1], levels[2], levels[3]);
    zox_tst_check(drink_level(4, 4, 0) == 0, "the last one lowered isn't empty");
    zox_delete(item);
    zox_delete(user);
    zox_delete(realm_stat);
}
