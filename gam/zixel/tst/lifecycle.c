static entity zixel_test_realm;
static entity zixel_test_sky;
static entity zixel_test_parent;
static entity zixel_test_atlas;
static entity zixel_test_material;
static entity zixel_test_shader;
static entity zixel_test_meshes[4];
static entity zixel_test_character;
static entity zixel_test_blocks[4];
static entity zixel_test_chunks[4];
static byte zixel_test_tiles[4][chunk2_length * chunk2_length];
static lint zixel_test_seed;
static int zixel_test_indices_before_edit;

static void zixel_check_world(ecs* world, entity realm, byte restarted) {
    const entity parent = zox_get_child_by_id(world, realm, zox_id(Chunk2Parent));
    const entity atlas = zox_get_link(world, parent, MeshTextureLink);
    zox_tst_check(zox_alive(parent) && zox_alive(atlas) && zox_get_parent(world, atlas) == realm,
        "the realm did not own the tile world and its atlas");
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
            zixel_test_meshes[i] = zox_get_link(world, chunk, TileMesh2Link);
        }
        const entity mesh = zox_get_link(world, chunk, TileMesh2Link);
        if (mesh) {
            const float2 origin = zox_getv(mesh, Position2);
            zox_tst_check(origin.x == position.x * chunk2_length * 0.5f &&
                origin.y == position.y * chunk2_length * 0.5f && zox_getv(mesh, Scale1) == 0.5f,
                "chunk [%i] has the wrong mesh origin or tile scale", i);
        }
        zox_tst_check(mesh && zox_get_parent(world, mesh) == chunk &&
            zox_get_link(world, mesh, MeshTextureLink) == atlas, "chunk [%i] lacked its linked mesh", i);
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
    if (phase == 3) {
        zox_tst_waiting = "the main menu after leaving the realm";
        if (state != zox_game_none || zox_alive(realm)) {
            return 0;
        }
        zox_tst_check(!zox_alive(zixel_test_realm) && !zox_alive(zixel_test_parent) &&
            !zox_alive(zixel_test_atlas) && !zox_alive(zixel_test_material) && !zox_alive(zixel_test_shader) &&
            !zox_alive(zixel_test_character), "exit retained a realm-owned world, render asset or character");
        for (int i = 0; i < 4; i++) {
            zox_tst_check(!zox_alive(zixel_test_blocks[i]) && !zox_alive(zixel_test_chunks[i]) &&
                !zox_alive(zixel_test_meshes[i]), "exit retained a block, chunk or mesh from the old realm");
        }
        const entity sky = zox_get_link(world, local_game, Skybox);
        zox_tst_check(sky == zixel_test_sky && zox_alive(sky), "leaving the realm removed or replaced the game sky");
        if (sky) {
            const color_rgb top = zox_getv(sky, ColorRGB);
            const SkyMenuPalette* menu = zox_get(sky, SkyMenuPalette);
            zox_tst_check(menu && !memcmp(&top, &menu->top, sizeof(top)), "leaving the realm did not restore the menu sky");
        }
        spawn_realm(world, local_game, zixel_test_seed);
        enter_new_realm(world, dbg_player, NULL);
        phase++;
        return 0;
    }
    zox_tst_waiting = phase == 4 ? "playing after restart" : "playing in the first realm";
    const entity character = zox_get_link(world, dbg_player, CharacterLink);
    if (state != zox_game_state_playing || !zox_alive(realm) || !zox_alive(character)) {
        return 0;
    }
    if (phase == 0) {
        zixel_test_realm = realm;
        zixel_test_sky = zox_get_link(world, local_game, Skybox);
        zox_tst_check(zixel_test_sky && zox_has(zixel_test_sky, Skybox2) &&
            zox_get_parent(world, zixel_test_sky) == local_game, "Zixel did not own a Sky2 background");
        zixel_test_seed = zox_getv(realm, Seed);
        zixel_test_parent = zox_get_child_by_id(world, realm, zox_id(Chunk2Parent));
        zixel_test_atlas = zox_get_link(world, zixel_test_parent, MeshTextureLink);
        zixel_test_material = zox_get_link(world, zixel_test_parent, MaterialLink);
        zixel_test_shader = zox_get_link(world, zixel_test_material, ShaderLink);
        zixel_test_character = character;
        zixel_check_world(world, realm, 0);
        realm_generate_start(world, realm);
        phase++;
        return 0;
    }
    if (phase == 1) {
        zox_tst_waiting = "the first realm to finish regenerating definitions";
        if (realm_generating(world, realm)) {
            return 0;
        }
        zixel_check_world(world, realm, 1);
        for (int i = 0; i < 4; i++) {
            zox_tst_check(find_block2(world, realm, i + 1) == zixel_test_blocks[i],
                "regeneration replaced definition [%i]", i + 1);
        }
        for (int i = 0; i < 4; i++) {
            if (zox_has(zixel_test_meshes[i], GenerateTileMesh2)) {
                zox_tst_waiting = "initial meshing to settle";
                return 0;
            }
        }
        const int2 tile = { chunk2_length - 1, chunk2_length - 1 };
        const byte previous = chunk2_read_tile(world, zixel_test_chunks[0], tile);
        zixel_test_indices_before_edit = zox_get(zixel_test_meshes[0], MeshIndicies)->length;
        chunk2_write_tile(world, zixel_test_chunks[0], tile, previous);
        zox_tst_check(!zox_has(zixel_test_meshes[0], GenerateTileMesh2), "a no-op edit queued a rebuild");
        chunk2_write_tile(world, zixel_test_chunks[0], tile, previous ? 0 : zixel_dirt);
        zox_tst_check(zox_has(zixel_test_meshes[0], GenerateTileMesh2), "a changed tile did not queue its mesh");
        for (int i = 1; i < 4; i++) {
            zox_tst_check(!zox_has(zixel_test_meshes[i], GenerateTileMesh2), "an edit queued neighboring mesh [%i]", i);
        }
        phase++;
        return 0;
    }
    if (phase == 2) {
        zox_tst_waiting = "the edited chunk mesh";
        if (zox_has(zixel_test_meshes[0], GenerateTileMesh2) || zox_has(zixel_test_meshes[0], MeshDirty)) {
            return 0;
        }
        zox_tst_check(zox_getv(zixel_test_meshes[0], MeshRenderCount) != zixel_test_indices_before_edit,
            "the changed index buffer did not reach the renderer");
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
    const entity sky = zox_get_link(world, local_game, Skybox);
    zox_tst_check(sky && sky == zixel_test_sky, "restart replaced the game-owned sky");
    if (sky) {
        const color_rgb top = zox_getv(sky, ColorRGB);
        const SkyGamePalette* playing = zox_get(sky, SkyGamePalette);
        zox_tst_check(playing && !memcmp(&top, &playing->top, sizeof(top)), "restart did not reapply the game palette");
    }
}
