// A world for tests that need no player: an explicit realm and terrain, with no app or game startup
//  - nothing streams until the test spawns a streamer (spawn_streamer, StreamerLevel 1) or a camera with one
//  - its seed: zox_tst_seed, else 666
//  - register the test with zox_tst_set_setup(name, NULL, 1), or zox_tst_world_setup (players) for no player at all
//  - the explicit fixture owns its biome, blocks and models; generated-content integration uses
//    zox_tst_generated_world_ready instead
int zox_tst_world_frames = 0;
entity zox_tst_world_realm = 0;
entity zox_tst_world_terrain = 0;

void zox_tst_world_folder(ecs* world, entity realm) {
    char home_path[max_path_characters];
    get_home_directory(home_path, sizeof(home_path));
    char* game_path = join_paths(home_path, game_name);
    create_new_directory(game_path);
    char* save_dir = join_paths(game_path, "tst_world");
    create_new_directory(save_dir);
    set_FolderPath(world, realm, save_dir);
    free(save_dir);
    free(game_path);
}

static entity zox_tst_world_block(ecs* world, entity biome, entity tag, byte material, color fill) {
    const entity block = zox_tst_blocks_add(world, zox_tst_world_realm, material, fill);
    zox_add_id(block, tag);
    add_to_BlockLinks(zox_getm(biome, BlockLinks), block);
    if (tag == zox_id(BlockGlowStone)) {
        zox_setv(block, BlockGlow, 85);
        zox_setv(block, BlockLight, 230);
    }
    if (tag == zox_id(BlockWater)) {
        const entity texture = zox_get_child_by_id(world, block, zox_id(Texture));
        zox_setv(texture, TextureFrames, 0);
        zox_setv(texture, TextureFrameRate, zox_water_frame_rate);
        zox_setv(texture, TextureSize, int2_single(powers_of_two[block_depth]));
        zox_setv(texture, Seed, 666);
        zox_setv(texture, FillColor, fill);
        zox_setv(texture, TextureFrame, 255);
        zox_setv(texture, TextureGPULink, 0);
        zox_add(texture, PreInitialize);
        set_texture_graph(world, texture, texture_graph_water);
    }
    return block;
}

static entity zox_tst_world_model(ecs* world, entity biome, entity tag, entity graph, int3 size, byte extra_depth, color fill) {
    const entity block = zox_tst_world_block(world, biome, tag, zox_block_material_solid, fill);
    zox_add(block, BlockVox);
    zox_setv(block, BlockModel, zox_block_vox);
    zox_setv(block, BlockLightPass, 1);
    zox_setv(block, BlockSize, size);
    zox_link(world, block, BlockPrefabLink, prefab_block_vox_instanced);
    const entity model = spawn_model_lods_generated(world, zox_tst_world_realm, "fixture block", graph, fill,
        block_furniture_depth(extra_depth), 666 + extra_depth);
    if (tag == zox_id(BlockLamp)) {
        zox_add(model, ColorGlows);
        zox_setv(block, BlockLight, 220);
        zox_setv(block, BlockLightOffset, ((byte3) { 0, 2, 0 }));
    }
    if (tag == zox_id(BlockDoor)) {
        zox_setv(block, BlockLightPass, block_light_pass_open);
        zox_setv(block, BlockCollider, zox_block_open);
    }
    zox_link(world, block, ModelLink, model);
    return block;
}

static void zox_tst_world_gravity(ecs* world, entity biome) {
    const entity block = zox_tst_world_block(world, biome, zox_id(BlockGravity), zox_block_material_solid,
        (color) { 150, 70, 220, 255 });
    zox_add(block, BlockVox);
    zox_setv(block, BlockModel, zox_block_vox);
    zox_setv(block, BlockLightPass, 1);
    zox_add(block, BlockPointed);
    zox_add(block, ModelAnimated);
    zox_link(world, block, BlockPrefabLink, prefab_block_vox_instanced);
    const entity graph = spawn_model_nodegraph_gravity_cube(world, zox_tst_world_realm);
    const entity2 off = spawn_blueprint_animation(world, zox_tst_world_realm, graph, 666, "fixture gravity off",
        block_model_depth(), gravity_cube_frames, gravity_cube_fps, 0);
    const entity2 on = spawn_blueprint_animation(world, zox_tst_world_realm, graph, 666, "fixture gravity on",
        block_model_depth(), gravity_cube_frames, gravity_cube_fps, 1);
    zox_link(world, block, ModelLink, off.x);
    zox_link(world, block, ActiveModelLink, on.x);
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
    const entity water = zox_tst_world_block(world, biome, zox_id(BlockWater), zox_block_material_liquid,
        (color) { 40, 100, 220, 200 });
    const entity oil = zox_tst_world_block(world, biome, zox_id(BlockOil), zox_block_material_oil,
        (color) { 30, 25, 35, 220 });
    for (byte kind = 0; kind < 2; kind++) for (byte level = 1; level < zox_water_level_source; level++) {
        const entity source = kind ? oil : water;
        const entity flowing = zox_tst_world_block(world, biome, zox_id(BlockWaterFlowing),
            kind ? zox_block_material_oil : zox_block_material_liquid, kind ? (color) { 30, 25, 35, 220 } :
            (color) { 40, 100, 220, 200 });
        zox_setv(flowing, BlockWaterLevel, level);
        zox_link(world, flowing, LiquidLink, source);
    }
    const entity filler = zox_tst_world_block(world, biome, zox_id(BlockFiller), zox_block_material_solid, color_white);
    zox_setv(filler, BlockModel, zox_block_vox);
    const entity flower = zox_tst_world_model(world, biome, zox_id(BlockFlower), block_graph_flowers, int3_single(1), 0,
        color_green);
    zox_setv(flower, BlockCollider, zox_block_air);     // walked through, so it stands on its ground
    zox_tst_world_model(world, biome, zox_id(BlockBed), block_graph_bed, (int3) { 2, 1, 1 }, 1,
        (color) { 140, 90, 50, 255 });
    zox_tst_world_model(world, biome, zox_id(BlockDoor), block_graph_door, (int3) { 1, 2, 1 }, 1,
        (color) { 120, 80, 45, 255 });
    zox_tst_world_model(world, biome, zox_id(BlockLamp), block_graph_lamp, (int3) { 1, 3, 1 }, 2,
        (color) { 70, 65, 60, 255 });
    zox_tst_world_gravity(world, biome);
    // a door's filler, as the game's (gam/zoxel/blocks/ins/door.c): light passes and it's walked through while its
    //  door's open (block_filler_voxel picks it for a door); without it a door's top was the solid filler, open or shut
    const entity door_filler = zox_tst_world_block(world, biome, zox_id(BlockFiller), zox_block_material_solid, color_white);
    zox_setv(door_filler, BlockModel, zox_block_vox);
    zox_setv(door_filler, BlockLightPass, block_light_pass_open);
    zox_setv(door_filler, BlockCollider, zox_block_open);
    // a chest, as the game's: one model, placed facing its placer (vodes/chests); last
    const entity chest = zox_tst_world_model(world, biome, zox_id(BlockChest), block_graph_chest, int3_single(1), 0,
        (color) { 110, 75, 45, 255 });
    zox_add(chest, BlockFacing);
    // a home's table, table lamp and window, as the game's (spawn_home_block): facing their placer, light passing them
    const entity table = zox_tst_world_model(world, biome, zox_id(BlockTable), block_graph_table, int3_single(1), 0,
        (color) { 110, 75, 45, 255 });
    const entity table_lamp = zox_tst_world_model(world, biome, zox_id(BlockTableLamp), block_graph_table_lamp,
        int3_single(1), 0, (color) { 70, 65, 60, 255 });
    zox_setv(table_lamp, BlockLight, 200);
    const entity window = zox_tst_world_model(world, biome, zox_id(BlockWindow), block_graph_window, int3_single(1), 0,
        (color) { 110, 75, 45, 255 });
    zox_add(table, BlockFacing);
    zox_add(table_lamp, BlockFacing);
    zox_add(window, BlockFacing);
    // a sign and the one hung on a side, as the game's (gam/zoxel/blocks/ins/sign.c), a table's model for theirs
    entity signs[2];
    for (byte i = 0; i < 2; i++) {
        signs[i] = zox_tst_world_model(world, biome, i ? zox_id(BlockSignMounted) : zox_id(BlockSign), block_graph_table,
            int3_single(1), 0, (color) { 110, 75, 45, 255 });
        zox_add(signs[i], BlockFacing);
        zox_setv(signs[i], BlockCollider, zox_block_air);
    }
    zox_add(signs[1], BlockMounted);
    zox_link(world, signs[0], BlockSideLink, signs[1]);
    // a torch and the one leant from a side, as the game's (gam/zoxel/blocks/ins/torch.c), a table's model for theirs
    entity torches[2];
    for (byte i = 0; i < 2; i++) {
        torches[i] = zox_tst_world_model(world, biome, i ? zox_id(BlockTorchMounted) : zox_id(BlockTorch), block_graph_table,
            int3_single(1), 0, (color) { 110, 75, 45, 255 });
        zox_add(torches[i], BlockFacing);
        zox_setv(torches[i], BlockCollider, zox_block_air);
        zox_setv(torches[i], BlockLight, 210);
        zox_setv(torches[i], BlockFire, ((float3) { 0, 0.25f, i ? -0.25f : 0 }));
        zox_setv(torches[i], BlockFireColor, ((color) { 255, 150, 40, 255 }));
    }
    zox_add(torches[1], BlockMounted);
    zox_link(world, torches[0], BlockSideLink, torches[1]);
    // tall grass and a road, a biome's own in the game (gam/zoxel/blocks/sys/families.c)
    const entity grass = zox_tst_world_model(world, biome, zox_id(BlockGrass), block_graph_flowers, int3_single(1), 0, color_green);
    zox_setv(grass, BlockCollider, zox_block_air);
    zox_tst_world_block(world, biome, zox_id(BlockRoad), zox_block_material_solid, (color) { 130, 125, 115, 255 });
    zox_tst_vox_blocks_add(world, zox_tst_world_realm, biome);
    const entity second = zox_ins(world, prefab_biome);
    zox_set_parent(world, second, zox_tst_world_realm);
    zox_link(world, second, RealmLink, zox_tst_world_realm);
    zox_setv(second, BlockLinks, 0);
    add_to_BiomeLinks(zox_getm(zox_tst_world_realm, BiomeLinks), second);
    const BlockLinks* blocks = zox_get(zox_tst_world_realm, BlockLinks);
    for (int i = 0; i < blocks->length; i++) {
        add_to_BlockLinks(zox_getm(second, BlockLinks), blocks->value[i]);
    }
    zox_tst_blocks_tilemap(world, zox_tst_world_realm);
    zox_tst_world_folder(world, zox_tst_world_realm);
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

// Generated characters, items and terrain remain app-level integration fixtures, not module unit data.
entity zox_tst_generated_world_ready(ecs* world) {
    zox_tst_world_frames++;
    if (zox_valid(zox_tst_world_terrain)) {
        return zox_tst_world_terrain;
    }
    zox_tst_waiting = "a generated realm of its own";
    if (!zox_valid(zox_tst_world_realm)) {
        const entity game = zox_valid(main_app) ? zox_get_link(world, main_app, GameLink) : 0;
        if (!zox_valid(game) || zox_tst_world_frames < 5) {
            return 0;
        }
        const char* seed_text = getenv("zox_tst_seed");
        const lint seed = seed_text && seed_text[0] ? atol(seed_text) : 666;
        zox_tst_world_realm = spawn_realm(world, game, seed);
        zox_tst_world_folder(world, zox_tst_world_realm);
        realm_generate_start(world, zox_tst_world_realm);
        return 0;
    }
    if (realm_generating(world, zox_tst_world_realm)) {
        return 0;
    }
    zox_tst_world_terrain = spawn_terrain(world, zox_tst_world_realm, zox_getv(zox_tst_world_realm, Seed));
    return 0;
}
