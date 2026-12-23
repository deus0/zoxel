// tst: town_name, a town carries its name from its seed (names/sys/generate.c), set at spawn
//  - three towns by hand, no parent region: seeds 1 and 2 each have a name, the two differ,
//    a second town of seed 1 repeats the first's name (the name is a function of the seed)
static entity zox_tst_town_names[3];
static const lint zox_tst_town_seeds[3] = { 1, 2, 1 };

static byte zox_tst_town_name_ready(ecs* world) {
    if (!zox_tst_town_names[0]) {
        for (int i = 0; i < 3; i++) {
            zox_tst_town_names[i] = spawn_town(world, prefab_town, 0, zox_tst_town_seeds[i],
                (int2) { 0, 0 }, (byte2) { 32, 32 }, 2, 3);
        }
    }
    return 1;
}

static void zox_tst_town_name_check(ecs* world) {
    (void) world;
    const char* names[3];
    for (int i = 0; i < 3; i++) {
        names[i] = zox_get(zox_tst_town_names[i], ZoxName)->value;
        zox_tst_check(names[i] && names[i][0], "town of seed [%i] has a name, got [%s]",
            zox_tst_town_seeds[i], names[i] ? names[i] : "(none)");
    }
    zox_tst_check(strcmp(names[0], names[1]) != 0, "towns of seeds [%i] and [%i] differ, both are [%s]",
        zox_tst_town_seeds[0], zox_tst_town_seeds[1], names[0] ? names[0] : "(none)");
    zox_tst_check(!strcmp(names[0], names[2]), "towns of seed [%i] share a name, got [%s] and [%s]",
        zox_tst_town_seeds[0], names[0] ? names[0] : "(none)", names[2] ? names[2] : "(none)");
}
