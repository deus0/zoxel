// tst: landfill_refine, a chunk generated coarse then refined as the stream comes keeps none of its coarse voxels above
//  its land
//  - landfill fills a refined chunk's voxels at its finer depth over its coarse ones, not cleared first (less work): a
//    coarse cell solid past its column's height, left solid where finer it's air, would be land above the land
//  - one real realm, biome, tunk and chunk, no world generation, streaming, cameras or players: the real landfill system
//    generates at depth 2 from a coarse height map, then at depth 4 from a fine one whose lower columns expose leftovers
//  - no landfill block (soil, sand, stone, obsidian) may remain above its column's fine height
//  - run: bash bsh/tst.sh landfill_refine
#define zox_tst_lr_coarse_depth 2
#define zox_tst_lr_fine_depth 4
byte zox_tst_lr_stage = 0;
entity zox_tst_lr_terrain = 0;
entity zox_tst_lr_tunk = 0;
entity zox_tst_lr_chunk = 0;
int zox_tst_lr_count = 0;
int zox_tst_lr_refined = 0, zox_tst_lr_checked = 0, zox_tst_lr_stale = 0, zox_tst_lr_unmatched = 0;

// High at each coarse map's sampled corner, lower inside that coarse cell: old coarse land would stick out after refining.
static inline byte zox_tst_lr_height(int x, int z) {
    return 15 - (x * 5 + z * 7) % 12;
}

static inline void zox_tst_lr_maps(ecs* world, byte depth) {
    const int length = octree_size(depth);
    zox_setv(zox_tst_lr_tunk, TunkLod, depth);
    HeightMap* heights = zox_getm(zox_tst_lr_tunk, HeightMap);
    BiomeMap* biomes = zox_getm(zox_tst_lr_tunk, BiomeMap);
    resize_HeightMap(heights, length * length);
    resize_BiomeMap(biomes, length * length);
    for (int z = 0; z < length; z++) for (int x = 0; x < length; x++) {
        const int scale = 1 << (zox_tst_lr_fine_depth - depth);
        const int index = z * length + x;
        heights->value[index] = zox_tst_lr_height(x * scale, z * scale);
        biomes->value[index] = 0;
    }
    zox_setv(zox_tst_lr_chunk, GenerateChunk, zox_generate_terrain_landfill);
}

static inline entity zox_tst_lr_block(ecs* world, entity realm, entity biome, entity id) {
    const entity block = zox_tst_blocks_add(world, realm, zox_block_material_solid, color_white);
    zox_add_id(block, id);
    zox_set_parent(world, block, biome);
    return block;
}

static inline void zox_tst_lr_spawn(ecs* world) {
    const entity realm = zox_tst_blocks_manager(world);
    const entity biome = zox_ins(world, prefab_biome);
    zox_set_parent(world, biome, realm);
    zox_link(world, biome, RealmLink, realm);
    zox_setv(realm, BiomeLinks, 0);
    add_to_BiomeLinks(zox_getm(realm, BiomeLinks), biome);
    zox_tst_lr_block(world, realm, biome, zox_id(BlockSoil));
    zox_tst_lr_block(world, realm, biome, zox_id(BlockSand));
    zox_tst_lr_block(world, realm, biome, zox_id(BlockStone));
    zox_tst_lr_block(world, realm, biome, zox_id(BlockObsidian));
    zox_tst_blocks_tilemap(world, realm);
    zox_tst_lr_terrain = spawn_terrain(world, realm, 666);
    zox_tst_lr_tunk = zox_ins(world, prefab_tunk2);
    zox_set_parent(world, zox_tst_lr_tunk, zox_tst_lr_terrain);
    zox_setv(zox_tst_lr_tunk, TunkPosition, int2_zero);
    zox_setv(zox_tst_lr_tunk, RenderDistance, 0);
    zox_setv(zox_tst_lr_tunk, GenerateTunk, 0);
    zox_tst_lr_chunk = spawn_chunk3_parent_chunk(world, prefab_chunk_lit, zox_tst_lr_terrain, int3_zero,
        zox_tst_lr_coarse_depth);
    zox_add(zox_tst_lr_chunk, TerrainChunk);
    zox_set_link(world, zox_tst_lr_chunk, TunkLink, zox_tst_lr_tunk);
    zox_tst_lr_maps(world, zox_tst_lr_coarse_depth);
}

// a landfill block (soil, sand, stone, obsidian): what it fills a column with up to its height
static inline byte zox_tst_lr_landfilled(ecs* world, entity block) {
    return zox_valid(block) && (zox_has(block, BlockSoil) || zox_has(block, BlockSand) || zox_has(block, BlockStone) ||
        zox_has(block, BlockObsidian));
}

// a refined chunk's landfill blocks above its columns' heights
static inline void zox_tst_lr_check_chunk(ecs* world, entity terrain, entity chunk) {
    const entity tunk = zox_get_link(world, chunk, TunkLink);
    if (!zox_valid(tunk) || !zox_has(tunk, HeightMap)) {
        return;
    }
    const byte full = zox_getv(terrain, NodeDepth);
    const byte depth = zox_getv(chunk, NodeDepth);
    const int length = octree_size(depth), shift = full - depth;
    const HeightMap* heights = zox_get(tunk, HeightMap);
    if (heights->length != length * length) {
        zox_tst_lr_unmatched++;
        return;
    }
    const BlockLinks* blocks = zox_get(zox_get_parent(world, terrain), BlockLinks);
    const int3 origin = chunk_position_to_block_position(zox_getv(chunk, ChunkPosition), full);
    const VoxelNode* voxels = zox_get(chunk, VoxelNode);
    zox_tst_lr_checked++;
    for (int x = 0; x < length; x++) for (int z = 0; z < length; z++) {
        const int height = heights->value[z * length + x];
        for (int y = 0; y < length; y++) {
            if (origin.y + (y << shift) <= height) {
                continue;
            }
            const byte voxel = getv_VoxelNode(voxels, depth, (byte3) { x, y, z });
            if (voxel && voxel <= blocks->length && zox_tst_lr_landfilled(world, blocks->value[voxel - 1])) {
                zox_tst_lr_stale++;
                if (zox_tst_lr_stale <= 6) {
                    const int3 p = zox_getv(chunk, ChunkPosition);
                    zox_log("[tst] landfill_refine: chunk [%i %i %i] depth [%i] voxel [%i %i %i] at height [%i] is land, its column's"
                        " height [%i]", p.x, p.y, p.z, depth, x, y, z, origin.y + (y << shift), height);
                }
            }
        }
    }
}

byte zox_tst_landfill_refine_ready(ecs* world) {
    zox_tst_progress(zox_tst_lr_stage);
    if (zox_tst_lr_stage == 0) {
        zox_tst_waiting = "the one-chunk fixture";
        zox_tst_lr_spawn(world);
        zox_tst_lr_stage = 1;
        return 0;
    }
    if (!zox_valid(zox_tst_lr_chunk)) {
        zox_tst_check(0, "the fixture chunk wasn't spawned");
        return 1;
    }
    if (zox_getv(zox_tst_lr_chunk, GenerateChunk) == zox_generate_terrain_landfill) {
        zox_tst_waiting = zox_tst_lr_stage == 1 ? "the coarse landfill" : "the refined landfill";
        return 0;
    }
    if (zox_tst_lr_stage == 1) {
        zox_tst_check(zox_getv(zox_tst_lr_chunk, NodeDepth) == zox_tst_lr_coarse_depth,
            "the coarse chunk generated at depth [%i]", zox_getv(zox_tst_lr_chunk, NodeDepth));
        zox_tst_lr_count = 1;
        zox_tst_lr_maps(world, zox_tst_lr_fine_depth);
        zox_tst_lr_stage = 2;
        return 0;
    }
    zox_tst_check(zox_getv(zox_tst_lr_chunk, NodeDepth) == zox_tst_lr_fine_depth,
        "the refined chunk generated at depth [%i]", zox_getv(zox_tst_lr_chunk, NodeDepth));
    zox_tst_lr_refined = 1;
    zox_tst_lr_check_chunk(world, zox_tst_lr_terrain, zox_tst_lr_chunk);
    return 1;
}

void zox_tst_landfill_refine_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] landfill_refine [%i] chunks coarse, [%i] refined, [%i] checked ([%i] heights at another depth), "
        "[%i] landfill voxels above their land", zox_tst_lr_count, zox_tst_lr_refined, zox_tst_lr_checked, zox_tst_lr_unmatched,
        zox_tst_lr_stale);
    zox_tst_check(zox_tst_lr_checked > 0, "no refined chunk was checked (coarse [%i], refined [%i])", zox_tst_lr_count,
        zox_tst_lr_refined);
    zox_tst_check(!zox_tst_lr_stale, "[%i] landfill voxels above their column's height: a coarse cell's left over",
        zox_tst_lr_stale);
}

static entity zox_tst_landfill_priority_chunk(ecs* world, int3 position, byte distance) {
    const entity chunk = spawn_chunk3_parent_chunk(world, prefab_chunk_lit, zox_tst_lr_terrain, position, 5);
    zox_add(chunk, TerrainChunk);
    zox_set_link(world, chunk, TunkLink, zox_tst_lr_tunk);
    zox_setv(chunk, RenderDistance, distance);
    zox_setv(chunk, GenerateChunk, zox_generate_terrain_landfill);
    return chunk;
}

static byte zox_tst_landfill_priority_ready(ecs* world) {
    static int stage;
    static entity farther, nearer;
    zox_tst_progress(stage);
    if (stage == 0) {
        zox_tst_lr_spawn(world);
        zox_tst_lr_maps(world, 5);
        zox_delete(zox_tst_lr_chunk);
        farther = zox_tst_landfill_priority_chunk(world, (int3) { 1, 0, 0 }, 5);
        nearer = zox_tst_landfill_priority_chunk(world, int3_zero, 0);
        stage++;
        return 0;
    }
    if (zox_has(nearer, PreInitialize) || zox_has(nearer, Initialize) || zox_has(farther, PreInitialize) || zox_has(farther, Initialize)) {
        zox_tst_waiting = "the two landfill chunks to initialize";
        return 0;
    }
    zox_run(world, zox_id(landfill_chunk_system));
    zox_tst_check(zox_getv(nearer, GenerateChunk) == zox_generate_terrain_vegetation &&
        zox_getv(farther, GenerateChunk) == zox_generate_terrain_landfill,
        "the far chunk created first was landfilled before the nearest one");
    return 1;
}

static void zox_tst_landfill_priority_check(ecs* world) {
    (void) world;
}

// tst: landfill_ores, ores in the stone (landfill_ore), pure: a common and a legendary ore over a 128 block cube
//  - each in patches (4 blocks a side cells, half their blocks), the common at about 1 in 128 blocks (2 ores), the legendary
//    rarer still, at least 4x so; most ore blocks have an ore block of theirs beside them (patches, not specks)
//  - the same seed the same blocks; no ores, all stone
//  - run: bash bsh/tst.sh landfill_ores
static byte zox_tst_landfill_ores_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_landfill_ores_check(ecs* world) {
    (void) world;
    const byte ids[2] = { 7, 9 }, rarities[2] = { 0, 4 }, stone = 3;
    const uint seed = 666;
    int counts[2] = { 0 }, beside = 0, total = 0, differ = 0, empty = 0;
    for (int x = 0; x < 128; x++) for (int y = -64; y < 64; y++) for (int z = 0; z < 128; z++) {
        const int3 b = { x, y, z };
        const byte v = landfill_ore(b, seed, ids, rarities, 2, stone);
        total++;
        differ += v != landfill_ore(b, seed, ids, rarities, 2, stone);
        empty += landfill_ore(b, seed, ids, rarities, 0, stone) != stone;
        if (v == stone) {
            continue;
        }
        counts[v == ids[1]]++;
        const int3 sides[6] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
        byte is_near = 0;
        for (byte d = 0; d < 6 && !is_near; d++) {
            is_near = landfill_ore(int3_add(b, sides[d]), seed, ids, rarities, 2, stone) == v;
        }
        beside += is_near;
    }
    const int ores = counts[0] + counts[1];
    zox_log("[tst] [metric] landfill_ores [%i] blocks: common [%i] legendary [%i], [%i] beside their own", total, counts[0],
        counts[1], beside);
    zox_tst_check(counts[0] * 200 > total && counts[0] * 30 < total, "the common ore is [%i] of [%i] blocks, not about 1 in 128",
        counts[0], total);
    zox_tst_check(counts[1] > 0 && counts[1] * 4 < counts[0], "the legendary ore [%i] isn't rarer than the common [%i]",
        counts[1], counts[0]);
    zox_tst_check(beside * 10 > ores * 8, "only [%i] of [%i] ore blocks have their own beside them", beside, ores);
    zox_tst_check(!differ, "[%i] blocks differ for the same seed", differ);
    zox_tst_check(!empty, "[%i] blocks are ore with no ores", empty);
}

void zox_tsts_heights(ecs* world) {
    (void) world;
    zox_tst_add("landfill_refine", zox_tst_landfill_refine_ready, zox_tst_landfill_refine_check, 30);
    zox_tst_set_setup("landfill_refine", zox_tst_world_setup, 1);
    zox_tst_add("landfill_priority", zox_tst_landfill_priority_ready, zox_tst_landfill_priority_check, 30);
    zox_tst_set_setup("landfill_priority", zox_tst_world_setup, 1);
    zox_tst_add("landfill_ores", zox_tst_landfill_ores_ready, zox_tst_landfill_ores_check, 10);
    zox_tst_set_setup("landfill_ores", NULL, 1);
}
