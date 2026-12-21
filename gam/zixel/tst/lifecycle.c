static entity zixel_test_realm;
static entity zixel_test_parent;
static entity zixel_test_grid;
static entity zixel_test_character;
static entity zixel_test_blocks[4];
static entity zixel_test_chunks[4];
static byte zixel_test_tiles[4][chunk2_length * chunk2_length];
static lint zixel_test_seed;

static void zixel_check_world(ecs* world, entity realm, byte restarted) {
    const entity parent = zox_get_child_by_id(world, realm, zox_id(Chunk2Parent));
    zox_tst_check(zox_alive(parent) && zox_get_parent(world, world_grid2D) == parent,
        "the realm did not own both the tile world and its grid");
    int definitions = 0;
    int parents = 0;
    iter children = zox_children(world, realm);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            definitions += zox_has(children.entities[i], Block2);
            parents += zox_has(children.entities[i], Chunk2Parent);
        }
    }
    zox_tst_check(definitions == 4 && parents == 1, "expected four definitions and one world, got [%i,%i]", definitions, parents);
    int populated = 0;
    int empty = 0;
    const char* names[] = { "grass", "dirt", "stone", "sand" };
    for (int i = 0; i < 4; i++) {
        const entity block = find_block2(world, realm, i + 1);
        const int2 position = { (i & 1) - 1, (i >> 1) - 1 };
        const entity chunk = find_chunk2(world, parent, position);
        zox_tst_check(block && zox_getv(block, Seed) == seed_of(zixel_test_seed, names[i], 0),
            "tile definition [%i] was absent or had the wrong seed", i + 1);
        zox_tst_check(chunk, "chunk [%i,%i] was absent", position.x, position.y);
        if (!chunk) {
            continue;
        }
        const int2 direction = { position.x == -1 ? 1 : -1, 0 };
        const entity adjacent = find_chunk2(world, parent, int2_add(position, direction));
        zox_tst_check(adjacent && chunk2_neighbor(world, chunk, direction) == adjacent,
            "deferred terrain spawn did not link chunk [%i,%i] to its neighbor", position.x, position.y);
        if (!restarted) {
            zixel_test_blocks[i] = block;
            zixel_test_chunks[i] = chunk;
        }
        byte tiles[chunk2_length * chunk2_length];
        to_array_TileNode(zox_get(chunk, TileNode), chunk2_depth, tiles);
        for (int j = 0; j < sizeof(tiles); j++) {
            populated += tiles[j] > 0 && tiles[j] <= zixel_sand;
            empty += tiles[j] == 0;
        }
        if (restarted) {
            zox_tst_check(!memcmp(tiles, zixel_test_tiles[i], sizeof(tiles)), "restart changed the contents of chunk [%i]", i);
        } else {
            memcpy(zixel_test_tiles[i], tiles, sizeof(tiles));
        }
    }
    zox_tst_check(populated > 0 && empty > 0 && populated + empty == sizeof(zixel_test_tiles),
        "the fixture lost its mix of air and valid tiles");
}

static byte zixel_lifecycle_ready(ecs* world) {
    static byte phase;
    if (!zox_alive(local_game) || !zox_alive(dbg_player)) {
        zox_tst_waiting = "the local game and player";
        return 0;
    }
    const byte state = zox_getv(local_game, GameState);
    const entity realm = zox_get_link(world, local_game, RealmLink);
    if (phase == 2) {
        zox_tst_waiting = "the main menu after leaving the realm";
        if (state != zox_game_none || zox_alive(realm)) {
            return 0;
        }
        zox_tst_check(!zox_alive(zixel_test_realm) && !zox_alive(zixel_test_parent) &&
            !zox_alive(zixel_test_grid) && !zox_alive(zixel_test_character) && !world_grid2D,
            "exit retained the old realm, tile world, grid or player character");
        for (int i = 0; i < 4; i++) {
            zox_tst_check(!zox_alive(zixel_test_blocks[i]) && !zox_alive(zixel_test_chunks[i]),
                "exit retained a block or chunk from the old realm");
        }
        spawn_realm(world, local_game, zixel_test_seed);
        enter_new_realm(world, dbg_player, NULL);
        phase++;
        return 0;
    }
    zox_tst_waiting = phase == 3 ? "playing after restart" : "playing in the first realm";
    const entity character = zox_get_link(world, dbg_player, CharacterLink);
    if (state != zox_game_state_playing || !zox_alive(realm) || !zox_alive(character)) {
        return 0;
    }
    if (phase == 0) {
        zixel_test_realm = realm;
        zixel_test_seed = zox_getv(realm, Seed);
        zixel_test_parent = zox_get_child_by_id(world, realm, zox_id(Chunk2Parent));
        zixel_test_grid = world_grid2D;
        zixel_test_character = character;
        zixel_check_world(world, realm, 0);
        zox_setv(realm, GenerateRealm, zox_generate_realm_start);
        phase++;
        return 0;
    }
    if (phase == 1) {
        zox_tst_waiting = "the first realm to finish regenerating definitions";
        if (zox_getv(realm, GenerateRealm) != zox_generate_realm_none) {
            return 0;
        }
        zixel_check_world(world, realm, 1);
        for (int i = 0; i < 4; i++) {
            zox_tst_check(find_block2(world, realm, i + 1) == zixel_test_blocks[i],
                "regeneration replaced definition [%i]", i + 1);
        }
        button_event_end_game(world, (ClickEventData) { .clicker = dbg_player });
        phase++;
        return 0;
    }
    return 1;
}

static void zixel_lifecycle_check(ecs* world) {
    const entity realm = zox_get_link(world, local_game, RealmLink);
    zox_tst_check(realm != zixel_test_realm && zox_getv(realm, Seed) == zixel_test_seed,
        "restart did not create a new realm with the same seed");
    zixel_check_world(world, realm, 1);
}
