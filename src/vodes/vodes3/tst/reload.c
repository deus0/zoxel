// tst: grass_reload, one hand-built instanced block saved and loaded restores exactly one live linked renderer instance
static entity zox_tst_reload_realm;
static entity zox_tst_reload_terrain;
static entity zox_tst_reload_chunk;
static entity zox_tst_reload_instance;
static entity zox_tst_reload_block;
static byte zox_tst_reload_stage;

static entity zox_tst_vodes_fixture_block(ecs* world, byte depth) {
    const entity realm = zox_tst_reload_realm;
    BlockLinks* blocks = zox_getm(realm, BlockLinks);
    const entity block = zox_new();
    zox_setv(block, BlockIndex, 1);
    zox_set_parent(world, block, realm);
    zox_link(world, block, BlockPrefabLink, prefab_static_instance_mesh);
    const entity model = spawn_vox_lods(world, realm, "fixture reload", depth, NULL);
    zox_link(world, block, ModelLink, model);
    zox_link(world, realm, TerrainLink, zox_tst_reload_terrain);
    add_to_BlockLinks(blocks, block);
    return block;
}

static entity zox_tst_grass_reload_spawn(ecs* world) {
    const entity terrain = zox_get_parent(world, zox_tst_reload_chunk);
    const BlockLinks* blocks = zox_get(zox_get_parent(world, terrain), BlockLinks);
    const byte depth = zox_getv(zox_tst_reload_chunk, NodeDepth);
    const float scale = zox_getv(terrain, BlockScale);
    byte is_vode[blocks->length];
    zero_memory(is_vode, blocks->length);
    is_vode[0] = 1;
    UpdateBlockEntities data = {
        .chunk_scalev = scale,
        .terrain_block_scale = scale,
        .chunk_positionf = zox_getv(zox_tst_reload_chunk, Position3D),
        .render_depth = depth,
        .render_disabled = 0,
    };
    spawn_vodes_dive(world, &data, zox_tst_reload_chunk, blocks->length, is_vode, blocks->value,
        zox_getm(zox_tst_reload_chunk, VoxelNode), byte3_zero, 0, depth, int3_zero);
    const VoxelNode* leaf = get_VoxelNode(zox_get(zox_tst_reload_chunk, VoxelNode), depth, (byte3) { 8, 8, 8 });
    if (!is_linked_VoxelNode(leaf)) {
        return 0;
    }
    return get_entity_VoxelNode(leaf);
}

static int zox_tst_grass_reload_count(ecs* world) {
    int count = 0;
    zox_each_begin(RendererInstance);
        count += zox_get_parent(world, e) == zox_tst_reload_chunk;
    zox_each_end();
    return count;
}

static byte zox_tst_grass_reload_ready(ecs* world) {
    if (!zox_tst_reload_terrain) {
        zox_tst_reload_realm = zox_tst_blocks_manager(world);
        zox_setv(zox_tst_reload_realm, Seed, 666);
        zox_tst_world_folder(world, zox_tst_reload_realm);
        zox_tst_reload_terrain = spawn_terrain(world, zox_tst_reload_realm, 666);
        return 0;
    }
    if (!zox_tst_reload_chunk) {
        const byte depth = zox_getv(zox_tst_reload_terrain, NodeDepth);
        zox_tst_reload_block = zox_tst_vodes_fixture_block(world, depth);
        zox_tst_reload_chunk = spawn_chunk3_parent_chunk(world, prefab_chunk_lit, zox_tst_reload_terrain, int3_zero, depth);
        set_VoxelNode(zox_getm(zox_tst_reload_chunk, VoxelNode), depth, (byte3) { 8, 8, 8 }, 1);
        zox_tst_reload_instance = zox_tst_grass_reload_spawn(world);
        zox_tst_reload_stage = 1;
        return 0;
    }
    zox_tst_progress(zox_tst_reload_stage);
    if (zox_tst_reload_stage == 1) {
        zox_tst_waiting = "the first instance's LOD link";
        if (!zox_valid(zox_tst_reload_instance)) {
            zox_tst_check(0, "the fixture's direct spawn created no instance");
            return 1;
        }
        if (!zox_valid(zox_get_link(world, zox_tst_reload_instance, InstanceLink))) {
            return 0;
        }
        zox_tst_check(zox_get_link(world, zox_tst_reload_instance, BlockLink) == zox_tst_reload_block,
            "the spawned instance has the wrong block link");
        zox_tst_check(zox_get_link(world, zox_tst_reload_instance, ChunkLink) == zox_tst_reload_chunk,
            "the spawned instance has the wrong chunk link");
        zox_tst_check(!zox_has(zox_tst_reload_instance, BlockSpawned), "the spawn event survived the reset phase");
        char filename[128];
        get_chunk_filename(filename, int3_zero);
        char* path = join_path(zox_get(zox_tst_reload_realm, FolderPath)->value, filename);
        FILE* file = fopen(path, "wb");
        zox_tst_check(file, "the fixture couldn't create its chunk file");
        if (file) {
            save_voxel_node(file, zox_get(zox_tst_reload_chunk, VoxelNode));
            save_chunk_sections(file, NULL, NULL);
            fclose(file);
        }
        free(path);
        destroy_vodes(world, zox_getm(zox_tst_reload_chunk, VoxelNode));
        zox_tst_check(!zox_valid(zox_tst_reload_instance), "destroying the chunk's voxels left its instance alive");
        zox_tst_check(zox_tst_grass_reload_count(world) == 0, "the antithesis still has live renderer instances");
        zox_tst_check(load_chunk(world, zox_tst_reload_realm, int3_zero, zox_getm(zox_tst_reload_chunk, VoxelNode), NULL, NULL),
            "the chunk didn't reload");
        zox_tst_reload_instance = zox_tst_grass_reload_spawn(world);
        zox_tst_reload_stage = 2;
        return 0;
    }
    zox_tst_waiting = "the reloaded instance's LOD link";
    if (!zox_valid(zox_tst_reload_instance)) {
        zox_tst_check(0, "the reloaded voxel created no instance");
        return 1;
    }
    return zox_valid(zox_get_link(world, zox_tst_reload_instance, InstanceLink));
}

static void zox_tst_grass_reload_check(ecs* world) {
    zox_tst_check(zox_tst_reload_stage == 2, "the reload stopped at stage [%i]", zox_tst_reload_stage);
    zox_tst_check(zox_tst_grass_reload_count(world) == 1, "the reloaded chunk has [%i] renderer instances, expected one",
        zox_tst_grass_reload_count(world));
    zox_tst_check(zox_valid(zox_get_link(world, zox_tst_reload_instance, InstanceLink)), "the reloaded instance has no LOD link");
}

void zox_tsts_grass_reload(void) {
#ifndef zox_module_universe
    zox_tst_add("grass_reload", zox_tst_grass_reload_ready, zox_tst_grass_reload_check, 30);
    zox_tst_set_setup("grass_reload", NULL, 1);
#endif
}
