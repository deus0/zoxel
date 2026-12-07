// tst: coop_homes, two new players spawn inside their own homes with the bed as their respawn point
//  - a whole world (towns aren't in the test level), seed zox_tst_seed
//  - run: bash bsh/tst.sh coop_homes
static entity zox_tst_coop_homes[2];
static uint zox_tst_coop_town_homes = 0;

static void zox_tst_coop_homes_setup() {
    is_split_screen = 1;
}

static byte zox_tst_coop_homes_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    if (players_playing < 2 || zox_getv(zox_players[1], PlayerState) != zox_player_state_playing ||
        !zox_valid(zox_get_link(world, zox_players[1], CharacterLink)))
    {
        zox_tst_waiting = "the second player playing";
        return 0;
    }
    entity homes[zox_children_capacity];
    zox_tst_coop_town_homes = zox_get_children_by_id(world, player_spawn_town, homes, zox_children_capacity, zox_id(Home));
    for (int i = 0; i < 2 && zox_tst_coop_town_homes; i++) {
        zox_tst_coop_homes[i] = homes[i % zox_tst_coop_town_homes];
    }
    return 1;
}

static void zox_tst_coop_homes_check(ecs* world) {
    const float scale = zox_getv(local_terrain, BlockScale);
    const float half_height = zox_getv(prefab_character3_player, Bounds3D).y;
    for (int i = 0; i < 2; i++) {
        const entity home = zox_tst_coop_homes[i];
        zox_tst_check(zox_valid(home), "player [%i] has no home (no towns?)", i + 1);
        if (!zox_valid(home)) {
            continue;
        }
        const TownHome h = town_home(world, home);
        const int2 half = home_half_local(&h);
        const entity character = zox_get_link(world, zox_players[i], CharacterLink);
        const int3 block = real_position_to_block_position(zox_getv(character, Position3D), scale);
        const int2 local = build_unturn(h.facing, int2_sub((int2) { block.x, block.z }, h.center));
        const byte inside = abs(local.x) < half.x && abs(local.y) < half.y && block.y == h.floor + 2;
        zox_log("[tst] player [%i] spawned at [%i %i %i], home [%s] floor [%i] facing [%i] half [%i %i] local [%i %i], inside [%i]", i + 1,
            block.x, block.y, block.z, zox_get_name(home), h.floor, h.facing, half.x, half.y, local.x, local.y, inside);
        zox_tst_check(inside, "player [%i] didn't spawn inside its home at floor level", i + 1);
        const float3 expected = home_bed_respawn(world, home, scale, half_height);
        zox_tst_check(zox_has(zox_players[i], HomePosition), "player [%i] has no bed respawn point", i + 1);
        if (zox_has(zox_players[i], HomePosition)) {
            zox_tst_check(float3_distance(zox_getv(zox_players[i], HomePosition), expected) < 0.0001f,
                "player [%i]'s respawn isn't beside its home's bed", i + 1);
        }
    }
    if (!zox_valid(zox_tst_coop_homes[0]) || !zox_valid(zox_tst_coop_homes[1])) {
        return;
    }
    zox_tst_check(zox_get_parent(world, zox_tst_coop_homes[0]) == zox_get_parent(world, zox_tst_coop_homes[1]),
        "the players spawned in different towns");
    zox_log("[tst] their town has [%i] homes", zox_tst_coop_town_homes);
    if (zox_tst_coop_town_homes >= 2) {
        zox_tst_check(zox_tst_coop_homes[0] != zox_tst_coop_homes[1], "both players spawned at the same home, of [%i]",
            zox_tst_coop_town_homes);
    }
}

void zox_tsts_coop_homes(ecs* world) {
    (void) world;
    zox_tst_add("coop_homes", zox_tst_coop_homes_ready, zox_tst_coop_homes_check, 150);
    zox_tst_set_game("coop_homes");
    zox_tst_set_setup("coop_homes", zox_tst_coop_homes_setup, 0);
}
