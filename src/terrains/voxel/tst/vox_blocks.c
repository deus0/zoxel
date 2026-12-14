// A fixture: block voxes of the tests' own, their models filled here (no graph, tag or realm block looked up)
//  - single: 1 x 1 x 1, a few stalks; wide: 2 x 1 x 1 across x (as a bed); tall: 1 x 2 x 1 across y (as a door)
//  - a sized one's other cells hold the realm's filler (block_filler_voxel), its ground a solid cube of its own
//  - world_only.c adds them to its realm (zox_tst_vox_blocks_add); their voxels: zox_tst_vox_value (read each time:
//    the realm's blocks are indexed again once its biomes generate, realm_blocks_dirty_system)
//  - used by vode_links_unload, vode_links_stream, perf_vode_edits, vox_instances_stress
#define zox_tst_vox_single 0
#define zox_tst_vox_wide 1
#define zox_tst_vox_tall 2
entity zox_tst_vox_blocks[3];
entity zox_tst_vox_ground_block = 0;
entity zox_tst_vox_models[3];

// a fixture block's voxel value
static inline byte zox_tst_vox_value(ecs* world, byte kind) {
    return zox_getv(zox_tst_vox_blocks[kind], BlockIndex);
}

static inline byte zox_tst_vox_ground(ecs* world) {
    return zox_getv(zox_tst_vox_ground_block, BlockIndex);
}

// a voxel of a kind's model, 0 air: stalks on every 4th column, a low slab, a thin panel
static inline byte zox_tst_vox_fill(byte kind, int x, int y, int z, int length) {
    if (kind == zox_tst_vox_single) {
        return x % 4 == 1 && z % 4 == 1 && y < 2 + (x * 3 + z * 5) % (length - 2) ? 1 + (y & 1) : 0;
    }
    if (kind == zox_tst_vox_wide) {
        return y < length / 8 ? 1 + x / length : 0;
    }
    return z >= length / 4 && z < length / 4 + 2 ? 1 + y / length : 0;
}

static entity zox_tst_vox_model(ecs* world, entity realm, byte kind, int3 size) {
    const byte depth = block_model_depth() + (kind != zox_tst_vox_single);
    ModelLods lods = { 0 };
    const entity model = spawn_vox_lods(world, realm, "fixture vox", depth, &lods);
    const int length = octree_size(block_model_depth());
    VoxelNode* voxels = zox_getm(model, VoxelNode);
    for (int x = 0; x < size.x * length; x++)
    for (int y = 0; y < size.y * length; y++)
    for (int z = 0; z < size.z * length; z++) {
        const byte value = zox_tst_vox_fill(kind, x, y, z, length);
        if (value) {
            set_VoxelNode(voxels, depth, (byte3) { x, y, z }, value);
        }
    }
    zox_setv(model, ChunkSize, byte3_to_int3(get_bounds_VoxelNode(voxels, depth)));
    ColorRGBs* colors = zox_getm(model, ColorRGBs);
    resize_ColorRGBs(colors, 2);
    colors->value[0] = (color_rgb) { 90, 160, 70 };
    colors->value[1] = (color_rgb) { 150, 100, 60 };
    zox_add(model, VoxelNodeDirty);
    for (byte d = 0; d <= depth; d++) {
        zox_add(lods.value[d], BuildMesh);
    }
    return model;
}

static entity zox_tst_vox_block(ecs* world, entity realm, entity biome, byte kind, int3 size) {
    const entity block = zox_tst_blocks_add(world, realm, zox_block_material_solid, color_white);
    add_to_BlockLinks(zox_getm(biome, BlockLinks), block);
    zox_add(block, BlockVox);
    zox_setv(block, BlockModel, zox_block_vox);
    zox_setv(block, BlockLightPass, 1);
    zox_setv(block, BlockSize, size);
    zox_link(world, block, BlockPrefabLink, prefab_block_vox_instanced);
    zox_tst_vox_models[kind] = zox_tst_vox_model(world, realm, kind, size);
    zox_link(world, block, ModelLink, zox_tst_vox_models[kind]);
    zox_tst_vox_blocks[kind] = block;
    return block;
}

// adds the fixture's blocks to a realm and one of its biomes, before its tilemap is made
void zox_tst_vox_blocks_add(ecs* world, entity realm, entity biome) {
    const entity ground = zox_tst_blocks_add(world, realm, zox_block_material_solid, (color) { 110, 110, 100, 255 });
    add_to_BlockLinks(zox_getm(biome, BlockLinks), ground);
    zox_tst_vox_ground_block = ground;
    zox_tst_vox_block(world, realm, biome, zox_tst_vox_single, int3_single(1));
    zox_tst_vox_block(world, realm, biome, zox_tst_vox_wide, (int3) { 2, 1, 1 });
    zox_tst_vox_block(world, realm, biome, zox_tst_vox_tall, (int3) { 1, 2, 1 });
}
