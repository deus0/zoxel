// A world for tests that need no player: an explicit realm and terrain, with no app or game startup
//  - nothing streams until the test spawns a streamer (spawn_streamer, StreamerLevel 1) or a camera with one
//  - its seed: zox_tst_seed, else 666
//  - register the test with zox_tst_set_setup(name, NULL, 1), or zox_tst_world_setup for no player at all
//  - the test owns its biome and blocks; no generated game content is loaded
int zox_tst_world_frames = 0;
entity zox_tst_world_realm = 0;
entity zox_tst_world_terrain = 0;

void zox_tst_world_setup() {
    zox_is_players = 0;
}

static void zox_tst_world_block(ecs* world, entity biome, entity tag, byte material, color fill) {
    const entity block = zox_tst_blocks_add(world, zox_tst_world_realm, material, fill);
    zox_add_id(block, tag);
    add_to_BlockLinks(zox_getm(biome, BlockLinks), block);
    if (tag == zox_id(BlockGlowStone)) {
        zox_setv(block, BlockLight, 15);
    }
}

static entity zox_tst_world_spawn(ecs* world) {
    zox_tst_world_realm = zox_tst_blocks_manager(world);
    const char* seed_text = getenv("zox_tst_seed");
    const lint seed = seed_text && seed_text[0] ? atol(seed_text) : 666;
    zox_setv(zox_tst_world_realm, Seed, seed);
    const entity biome = zox_ins(world, prefab_biome);
    zox_set_parent(world, biome, zox_tst_world_realm);
    zox_link(world, biome, RealmLink, zox_tst_world_realm);
    zox_setv(biome, BlockLinks, 0);
    zox_setv(zox_tst_world_realm, BiomeLinks, 0);
    add_to_BiomeLinks(zox_getm(zox_tst_world_realm, BiomeLinks), biome);
    zox_tst_world_block(world, biome, zox_id(BlockSoil), zox_block_material_solid, (color) { 120, 80, 48, 255 });
    zox_tst_world_block(world, biome, zox_id(BlockSoilGrass), zox_block_material_solid, (color) { 80, 160, 64, 255 });
    zox_tst_world_block(world, biome, zox_id(BlockSand), zox_block_material_solid, (color) { 200, 190, 130, 255 });
    zox_tst_world_block(world, biome, zox_id(BlockStone), zox_block_material_solid, (color) { 120, 120, 120, 255 });
    zox_tst_world_block(world, biome, zox_id(BlockObsidian), zox_block_material_solid, (color) { 30, 24, 40, 255 });
    zox_tst_world_block(world, biome, zox_id(BlockBricks), zox_block_material_solid, (color) { 150, 70, 60, 255 });
    zox_tst_world_block(world, biome, zox_id(BlockGlowStone), zox_block_material_solid, (color) { 255, 220, 100, 255 });
    zox_tst_world_block(world, biome, zox_id(BlockWater), zox_block_material_liquid, (color) { 40, 100, 220, 200 });
    zox_tst_world_block(world, biome, zox_id(BlockOil), zox_block_material_oil, (color) { 30, 25, 35, 220 });
    const entity second = zox_ins(world, prefab_biome);
    zox_set_parent(world, second, zox_tst_world_realm);
    zox_link(world, second, RealmLink, zox_tst_world_realm);
    zox_setv(second, BlockLinks, 0);
    add_to_BiomeLinks(zox_getm(zox_tst_world_realm, BiomeLinks), second);
    const BlockLinks* blocks = zox_get(zox_tst_world_realm, BlockLinks);
    for (int i = 0; i < blocks->length; i++) {
        add_to_BlockLinks(zox_getm(second, BlockLinks), blocks->value[i]);
    }
    // A test-owned save folder prevents streamed chunks from leaking into another run.
    char home_path[max_path_characters];
    get_home_directory(home_path, sizeof(home_path));
    char* game_path = join_paths(home_path, game_name);
    create_new_directory(game_path);
    char* save_dir = join_paths(game_path, "tst_world");
    create_new_directory(save_dir);
    set_FolderPath(world, zox_tst_world_realm, save_dir);
    free(save_dir);
    free(game_path);
    return zox_tst_world_realm;
}

entity zox_tst_world_ready(ecs* world) {
    zox_tst_world_frames++;
    if (zox_valid(zox_tst_world_terrain)) {
        return zox_tst_world_terrain;
    }
    zox_tst_waiting = "the explicit test realm and terrain";
    if (!zox_valid(zox_tst_world_realm)) {
        zox_tst_world_spawn(world);
        return 0;
    }
    zox_tst_world_terrain = spawn_terrain(world, zox_tst_world_realm, zox_getv(zox_tst_world_realm, Seed));
    return 0;
}
