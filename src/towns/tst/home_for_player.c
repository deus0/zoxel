// tst: home_for_player, local coop players' homes in a town of three (town_home_for): the first three their own, the
//  next two sharing the first two in order, a town of none gives none; each home's bed respawn is inside its walls
//  - run: bash bsh/tst.sh home_for_player
static entity zox_tst_hfp_town, zox_tst_hfp_empty;
static entity zox_tst_hfp_homes[3];
static const int2 zox_tst_hfp_positions[3] = { { 4, 4 }, { 12, 4 }, { 20, 4 } };

static byte zox_tst_home_for_player_ready(ecs* world) {
    if (!zox_tst_hfp_town) {
        zox_tst_hfp_town = spawn_town(world, prefab_town, 0, 7, (int2) { 8, 8 }, (byte2) { 32, 32 }, 2, 1);
        zox_setv(zox_tst_hfp_town, GenerateTown, 0);
        zox_tst_hfp_empty = spawn_town(world, prefab_town, 0, 8, (int2) { 40, 8 }, (byte2) { 8, 8 }, 2, 1);
        zox_setv(zox_tst_hfp_empty, GenerateTown, 0);
        for (int i = 0; i < 3; i++) {
            zox_tst_hfp_homes[i] = spawn_home(world, prefab_home, zox_tst_hfp_town, 666, zox_tst_hfp_positions[i],
                (byte2) { 6, 6 }, home_floor_level(20), 0);
        }
    }
    return 1;
}

static void zox_tst_home_for_player_check(ecs* world) {
    entity picked[3];
    byte shared;
    for (int i = 0; i < 3; i++) {
        picked[i] = town_home_for(world, zox_tst_hfp_town, i, &shared);
        zox_tst_check(zox_valid(picked[i]) && !shared, "player [%i] got no home of their own from a town of three", i);
    }
    const byte distinct = picked[0] != picked[1] && picked[1] != picked[2] && picked[0] != picked[2];
    zox_tst_check(distinct, "players 0, 1 and 2 don't each get a different home");
    zox_tst_check(town_home_for(world, zox_tst_hfp_town, 3, &shared) == picked[0] && shared == 1, "player 3 didn't wrap to the first home");
    zox_tst_check(town_home_for(world, zox_tst_hfp_town, 4, &shared) == picked[1], "player 4 didn't wrap to the second home");
    zox_tst_check(!town_home_for(world, zox_tst_hfp_empty, 0, &shared), "a town of no homes gave a home");
    for (int i = 0; i < 3; i++) {
        const entity home = zox_tst_hfp_homes[i];
        if (!zox_valid(home)) {
            continue;
        }
        const TownHome h = town_home(world, home);
        const float3 respawn = home_bed_respawn(world, home, 1, 0);
        const int3 block = (int3) { (int) respawn.x, (int) respawn.y, (int) respawn.z };
        const int2 local = build_unturn(h.facing, int2_sub((int2) { block.x, block.z }, h.center));
        const int2 half = home_half_local(&h);
        const byte inside = abs(local.x) < half.x && abs(local.y) < half.y && block.y == h.floor + 2;
        zox_tst_check(inside, "home [%i]'s bed respawn isn't inside its walls", i);
    }
}
