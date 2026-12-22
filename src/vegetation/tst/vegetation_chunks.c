// tst: vegetation_chunks, a tunk's vegetation drawn into its chunks stacked vertically (vegetation_chunk3_system)
//  - one real realm (a biome with its vegetation blocks), terrain, tunk and 2 chunks, no world generation or player:
//      the tunk's maps set by hand, columns between the grass and stone heights (render_distance_y 1)
//  - a tree low enough to cross the chunk above: wood every trunk height (get_tree_height), from whichever chunk, leaves
//      over its top, no soil under it
//  - weeds: soil at the ground, grass on it; flowers: a flower on it; dirt, and a column under the grass height: nothing
//  - weeds and a tree on ground a cave opened: nothing, the tree's trunk in the chunk over its ground too
//  - both chunks move on past their vegetation (GenerateCounter down from where it began)
//  - the trees' drawing (vegetation_draw_tree) is vegetation_across's, their places vegetation_trees'
#define zox_tst_vc_seed 666
static entity zox_tst_vc_chunks[2], zox_tst_vc_terrain;
static byte zox_tst_vc_work[2];    // each chunk's steps left as its vegetation began
static byte zox_tst_vc_ids[5];  // soil grass, grass, wood, flower, leaves
enum { vc_soil, vc_grass, vc_wood, vc_flower, vc_leaves };
static const struct { int x, z; byte height, vegetation; } zox_tst_vc_columns[] = {
    { 8, 8, 14, zox_vegetation_trees }, { 2, 2, 10, zox_vegetation_weeds }, { 4, 12, 12, zox_vegetation_flowers },
    { 12, 3, 12, zox_vegetation_dirt }, { 14, 14, 5, zox_vegetation_weeds },
    { 2, 7, 12, zox_vegetation_weeds }, { 2, 8, 15, zox_vegetation_trees },
};
#define zox_tst_vc_columns_count (int) (sizeof(zox_tst_vc_columns) / sizeof(*zox_tst_vc_columns))

static byte zox_tst_vc_block(ecs* world, entity realm, entity biome, entity id) {
    const entity block = zox_tst_blocks_add(world, realm, zox_block_material_solid, color_white);
    zox_add_id(block, id);
    add_to_BlockLinks(zox_getm(biome, BlockLinks), block);
    return zox_getv(block, BlockIndex);
}

// a voxel at a global height in the column, from the chunk holding it
static byte zox_tst_vc_at(ecs* world, int x, int y, int z) {
    const byte depth = zox_getv(zox_tst_vc_terrain, NodeDepth), length = octree_size(depth);
    if (y < 0 || y >= 2 * length) {
        return 0;
    }
    return getv_VoxelNode(zox_get(zox_tst_vc_chunks[y / length], VoxelNode), depth, (byte3) { x, y % length, z });
}

static void zox_tst_vc_spawn(ecs* world) {
    render_distance_y = 1;
    const entity realm = zox_tst_blocks_manager(world);
    const entity biome = zox_ins(world, prefab_biome);
    zox_set_parent(world, biome, realm);
    zox_link(world, biome, RealmLink, realm);
    zox_setv(realm, BiomeLinks, 0);
    add_to_BiomeLinks(zox_getm(realm, BiomeLinks), biome);
    const entity ids[5] = { zox_id(BlockSoilGrass), zox_id(BlockGrass), zox_id(BlockWood), zox_id(BlockFlower), zox_id(BlockLeaves) };
    for (int i = 0; i < 5; i++) {
        zox_tst_vc_ids[i] = zox_tst_vc_block(world, realm, biome, ids[i]);
    }
    zox_tst_blocks_tilemap(world, realm);
    zox_tst_vc_terrain = spawn_terrain(world, realm, zox_tst_vc_seed);
    const byte depth = zox_getv(zox_tst_vc_terrain, NodeDepth), length = octree_size(depth);
    const entity tunk = zox_ins(world, prefab_tunk2);
    zox_set_parent(world, tunk, zox_tst_vc_terrain);
    zox_setv(tunk, TunkPosition, int2_zero);
    zox_setv(tunk, TunkLod, depth);
    zox_setv(tunk, RenderDistance, 0);
    HeightMap* heights = zox_getm(tunk, HeightMap);
    BiomeMap* biomes = zox_getm(tunk, BiomeMap);
    VegetationMap* vegetation = zox_getm(tunk, VegetationMap);
    byte height_grid[length * length], biome_grid[length * length], vegetation_grid[length * length];
    memset(height_grid, 0, sizeof(height_grid));
    memset(biome_grid, 0, sizeof(biome_grid));
    memset(vegetation_grid, zox_vegetation_dirt, sizeof(vegetation_grid));
    for (int i = 0; i < zox_tst_vc_columns_count; i++) {
        const int index = int2_array_index((int2) { zox_tst_vc_columns[i].x, zox_tst_vc_columns[i].z }, int2_single(length));
        height_grid[index] = zox_tst_vc_columns[i].height;
        vegetation_grid[index] = zox_tst_vc_columns[i].vegetation;
    }
    from_array_HeightMap(heights, depth, height_grid);
    from_array_BiomeMap(biomes, depth, biome_grid);
    from_array_VegetationMap(vegetation, depth, vegetation_grid);
    // a region whose one worm opens the last two columns' ground
    const entity region = zox_new();
    CaveSegments mouth = { 0 };
    add_to_CaveSegments(&mouth, (CaveSegment) { { 2.5f, 12, 7 }, { 2.5f, 15.5f, 9 }, 2 });
    spawn_cave_worm(world, prefab_cave_worm, region, &mouth, 1);
    dispose_CaveSegments(&mouth);
    zox_set_link(world, tunk, RegionLink, region);
    for (int k = 0; k < 2; k++) {
        const entity chunk = spawn_chunk3_parent_chunk(world, prefab_chunk_lit, zox_tst_vc_terrain, (int3) { 0, k, 0 }, depth);
        zox_add(chunk, TerrainChunk);
        zox_set_link(world, chunk, TunkLink, tunk);
        const entity done[] = { zox_id(GenerateLandfill) };
        zox_tst_generate_from(world, chunk, done, 1);
        zox_tst_vc_chunks[k] = chunk;
        zox_tst_vc_work[k] = zox_getv(chunk, GenerateCounter);
    }
}

static byte zox_tst_vegetation_chunks_ready(ecs* world) {
    if (!zox_tst_vc_terrain) {
        zox_tst_vc_spawn(world);
        return 0;
    }
    zox_tst_waiting = "the chunks' vegetation";
    return !zox_has(zox_tst_vc_chunks[0], GenerateVegetation) &&
        !zox_has(zox_tst_vc_chunks[1], GenerateVegetation);
}

static void zox_tst_vegetation_chunks_check(ecs* world) {
    for (int k = 0; k < 2; k++) {
        zox_tst_check(zox_getv(zox_tst_vc_chunks[k], GenerateCounter) < zox_tst_vc_work[k],
            "chunk [%i] didn't go on to its next step: its work left [%i], [%i] as it began", k,
                zox_getv(zox_tst_vc_chunks[k], GenerateCounter), zox_tst_vc_work[k]);
    }
    const byte* ids = zox_tst_vc_ids;
    const byte length = octree_size(zox_getv(zox_tst_vc_terrain, NodeDepth));
    // the tree
    const int tx = zox_tst_vc_columns[0].x, tz = zox_tst_vc_columns[0].z, ground = zox_tst_vc_columns[0].height;
    const int trunk = get_tree_height((int2) { tx, tz }, zox_tst_vc_seed);
    zox_tst_check(ground + trunk >= length, "the tree [%i] tall at [%i] doesn't cross the chunk at [%i]", trunk, ground, length);
    int wood = 0;
    for (int h = 1; h <= trunk; h++) {
        wood += zox_tst_vc_at(world, tx, ground + h, tz) == ids[vc_wood];
    }
    zox_tst_check(wood == trunk, "[%i] of the tree's [%i] trunk blocks are wood", wood, trunk);
    zox_tst_check(zox_tst_vc_at(world, tx, ground + trunk + 1, tz) == ids[vc_leaves], "no leaves over the tree's trunk");
    zox_tst_check(zox_tst_vc_at(world, tx, ground, tz) != ids[vc_soil], "soil grass under the tree");
    // ground cover
    const int wx = zox_tst_vc_columns[1].x, wz = zox_tst_vc_columns[1].z, wy = zox_tst_vc_columns[1].height;
    zox_tst_check(zox_tst_vc_at(world, wx, wy, wz) == ids[vc_soil] && zox_tst_vc_at(world, wx, wy + 1, wz) == ids[vc_grass],
        "weeds are [%i] on [%i], not grass on soil", zox_tst_vc_at(world, wx, wy + 1, wz), zox_tst_vc_at(world, wx, wy, wz));
    const int fx = zox_tst_vc_columns[2].x, fz = zox_tst_vc_columns[2].z, fy = zox_tst_vc_columns[2].height;
    zox_tst_check(zox_tst_vc_at(world, fx, fy + 1, fz) == ids[vc_flower], "no flower over its ground");
    for (int i = 3; i < zox_tst_vc_columns_count; i++) {
        const int x = zox_tst_vc_columns[i].x, z = zox_tst_vc_columns[i].z, y = zox_tst_vc_columns[i].height;
        zox_tst_check(!zox_tst_vc_at(world, x, y, z) && !zox_tst_vc_at(world, x, y + 1, z), "column [%i] grew [%i] and [%i]",
            i, zox_tst_vc_at(world, x, y, z), zox_tst_vc_at(world, x, y + 1, z));
    }
}

void zox_tsts_vegetation_chunks(ecs* world) {
    zox_tst_add("vegetation_chunks", zox_tst_vegetation_chunks_ready, zox_tst_vegetation_chunks_check, 10);
    zox_tst_set_setup("vegetation_chunks", NULL, 1);
}
