// tst: perf_voxel_queries, what a body asks of voxel chunks (terrain_collision_system's queries), each on its own
//  - its own terrain (frame.c), 8 x 8 chunks of 16 blocks: a floor, steps a block up on it and pillars (perf_ground)
//  - block_solid: a block's solidity (its chunk, its octree, its block's BlockCollider), in one chunk, and in turns
//      either side of a chunk's side (each a search for its chunk)
//  - box_clear: a character's box stood on the ground, in nothing; push_out: the same sunk a little, pushed out of it;
//      push_out_4_blocks: over where four blocks meet, in all of them;
//      sweep: moved a metre along an axis; at 1024 places
//  - three ways to read the solid blocks round a box, a character's, one over where four blocks meet and one 2.5m a side: as today
//      (cells_today), as today but from a table of which voxels are solid made once (cells_table), and one walk down
//      the octree from its root with that table, a node of air or past the box left whole (cells_walk); each has to
//      count the same solid blocks. solid_table: that table made, of 64 blocks
//  - run: bash bsh/tst.sh perf_voxel_queries --release
#define zox_tst_vq_places 1024
#define zox_tst_vq_runs 20
#define zox_tst_vq_side 8       // chunks
#define zox_tst_vq_blocks 64

// a floor (its top at y 2), a step a block up on some 4 x 4 cells, a pillar of 6 blocks every 16
static byte zox_tst_perf_ground(const int3 block) {
    if (block.y < 4) {
        return 1;
    }
    if ((block.x & 15) == 8 && (block.z & 15) == 8) {
        return block.y < 10;
    }
    return block.y == 4 && (((block.x >> 2) * 7 + (block.z >> 2) * 13) & 7) == 0;
}

static byte zox_tst_perf_flat(const int3 block) {
    return block.y < 4;
}

static entity zox_tst_perf_terrain(ecs* world, zox_tst_tc_solid_fun is_solid) {
    int3 chunks[zox_tst_vq_side * zox_tst_vq_side];
    for (int i = 0; i < zox_tst_vq_side * zox_tst_vq_side; i++) {
        chunks[i] = (int3) { i % zox_tst_vq_side - zox_tst_vq_side / 2, 0, i / zox_tst_vq_side - zox_tst_vq_side / 2 };
    }
    const entity terrain = zox_tst_tc_spawn_terrain(world, chunks, zox_tst_vq_side * zox_tst_vq_side, is_solid);
    // its blocks as many as a game's
    BlockLinks* blocks = zox_getm(zox_get_link(world, terrain, RealmLink), BlockLinks);
    while (blocks->length < zox_tst_vq_blocks) {
        const entity block = zox_new();
        zox_setv(block, BlockCollider, zox_block_solid);
        add_to_BlockLinks(blocks, block);
    }
    return terrain;
}

static collision_terrain zox_tst_perf_terrain_data(ecs* world, entity terrain) {
    return (collision_terrain) { world, zox_get(zox_get_link(world, terrain, RealmLink), BlockLinks),
        zox_get(terrain, ChunkLinks), zox_getv(terrain, NodeDepth), zox_getv(terrain, BlockScale) };
}

// top of the ground at a place
static float zox_tst_perf_top(float x, float z, zox_tst_tc_solid_fun is_solid) {
    int3 block = { (int) floorf(x / zox_tst_tc_scale), 15, (int) floorf(z / zox_tst_tc_scale) };
    while (block.y && !is_solid(block)) {
        block.y--;
    }
    return (block.y + 1) * zox_tst_tc_scale;
}

static void zox_tst_vq_table(ecs* world, const BlockLinks* blocks, byte solid[256]) {
    memset(solid, 0, 256);
    for (int i = 0; i < blocks->length && i < 255; i++) {
        const byte collider = collision_voxel_collider(world, blocks, i + 1);
        solid[i + 1] = collider != zox_block_air;
    }
}

static int zox_tst_vq_cells_today(const collision_terrain* terrain, int3 from, int3 to) {
    collision_chunk_cache cache = { 0 };
    int count = 0;
    int3 b;
    for (b.x = from.x; b.x <= to.x; b.x++) for (b.y = from.y; b.y <= to.y; b.y++) for (b.z = from.z; b.z <= to.z; b.z++) {
        count += collision_block_solid(terrain, &cache, b);
    }
    return count;
}

static int zox_tst_vq_cells_table(const collision_terrain* terrain, const byte* solid, int3 from, int3 to) {
    collision_chunk_cache cache = { 0 };
    int count = 0;
    byte3 local;
    int3 b;
    for (b.x = from.x; b.x <= to.x; b.x++) for (b.y = from.y; b.y <= to.y; b.y++) for (b.z = from.z; b.z <= to.z; b.z++) {
        count += solid[collision_block_voxel(terrain, &cache, b, &local)];
    }
    return count;
}

// the solid blocks of a node in a range, both in its chunk's blocks
static int zox_tst_vq_walk(const VoxelNode* node, const byte* solid, int size, int3 at, int3 from, int3 to) {
    if (at.x > to.x || at.y > to.y || at.z > to.z || at.x + size <= from.x || at.y + size <= from.y || at.z + size <= from.z) {
        return 0;
    }
    const VoxelNode* children = size > 1 ? get_children_VoxelNode(node) : NULL;
    if (!children) {
        return !solid[node->value] ? 0 :
            (int_min(at.x + size - 1, to.x) - int_max(at.x, from.x) + 1) *
            (int_min(at.y + size - 1, to.y) - int_max(at.y, from.y) + 1) *
            (int_min(at.z + size - 1, to.z) - int_max(at.z, from.z) + 1);
    }
    const int half = size / 2;
    int count = 0;
    for (byte i = 0; i < octree_length; i++) {
        const int3 child = { at.x + (i & 1 ? half : 0), at.y + (i & 2 ? half : 0), at.z + (i & 4 ? half : 0) };
        count += zox_tst_vq_walk(&children[i], solid, half, child, from, to);
    }
    return count;
}

static int zox_tst_vq_cells_walk(const collision_terrain* terrain, const byte* solid, int3 from, int3 to) {
    collision_chunk_cache cache = { 0 };
    const int length = octree_size(terrain->depth);
    const int3 first = block_position_to_chunk_position(from, terrain->depth);
    const int3 last = block_position_to_chunk_position(to, terrain->depth);
    int count = 0;
    int3 c;
    for (c.x = first.x; c.x <= last.x; c.x++) for (c.y = first.y; c.y <= last.y; c.y++) for (c.z = first.z; c.z <= last.z; c.z++) {
        if (collision_chunk_select(terrain->world, &cache, terrain->chunks, c)) {
            const int3 at = { c.x * length, c.y * length, c.z * length };
            count += zox_tst_vq_walk(cache.octree, solid, length, at, from, to);
        }
    }
    return count;
}

static byte zox_tst_perf_voxel_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_vq_cells(const collision_terrain* terrain, const byte* solid, const obb* boxes, const char* name) {
    zox_tst_bench ways[3] = { { 0 } };
    int counts[3] = { 0 }, cells = 0;
    static int3 from[zox_tst_vq_places], to[zox_tst_vq_places];
    for (int i = 0; i < zox_tst_vq_places; i++) {
        collision_block_range(&boxes[i], terrain->block_scale, 0, &from[i], &to[i]);
        cells += (to[i].x - from[i].x + 1) * (to[i].y - from[i].y + 1) * (to[i].z - from[i].z + 1);
    }
    for (int run = 0; run < zox_tst_vq_runs; run++) {
        for (int way = 0; way < 3; way++) {
            counts[way] = 0;
            const double begin = get_time_ms();
            for (int loop = 0; loop < 4; loop++) for (int i = 0; i < zox_tst_vq_places; i++) {
                counts[way] += !way ? zox_tst_vq_cells_today(terrain, from[i], to[i]) :
                    way == 1 ? zox_tst_vq_cells_table(terrain, solid, from[i], to[i]) :
                    zox_tst_vq_cells_walk(terrain, solid, from[i], to[i]);
            }
            zox_tst_bench_add(&ways[way], get_time_ms() - begin, 4 * zox_tst_vq_places);
        }
    }
    const char* names[3] = { "today", "table", "walk" };
    for (int way = 0; way < 3; way++) {
        char what[48], item[48];
        snprintf(what, sizeof(what), "cells_%s_%s", names[way], name);
        snprintf(item, sizeof(item), "box of [%.1f] blocks", (double) cells / zox_tst_vq_places);
        zox_tst_check(counts[way] == counts[0], "[%s] counted [%i] solid blocks, today's way [%i]", what, counts[way], counts[0]);
        zox_tst_bench_log(&ways[way], what, item);
    }
}

static void zox_tst_vq_solids(const collision_terrain* terrain, const char* what, int3 a, int3 b) {
    zox_tst_bench bench = { 0 };
    int solid = 0;
    for (int run = 0; run < zox_tst_vq_runs; run++) {
        collision_chunk_cache cache = { 0 };
        solid = 0;
        const double begin = get_time_ms();
        for (int i = 0; i < 20000; i++) {
            const int3 at = i % 2 ? a : b;
            solid += collision_block_solid(terrain, &cache, (int3) { at.x, at.y, at.z + i / 2 % 8 });
        }
        zox_tst_bench_add(&bench, get_time_ms() - begin, 20000);
    }
    zox_tst_check(solid == 20000, "[%s] [%i] of [20000] floor blocks were solid", what, solid);
    zox_tst_bench_log(&bench, what, "read");
}

// boxes sunk in the ground, each pushed out of it
static void zox_tst_vq_push(const collision_terrain* terrain, const obb* boxes, const char* what) {
    zox_tst_bench bench = { 0 };
    int pushed = 0;
    for (int run = 0; run < zox_tst_vq_runs; run++) {
        pushed = 0;
        const double begin = get_time_ms();
        for (int i = 0; i < zox_tst_vq_places; i++) {
            collision_chunk_cache cache = { 0 };
            pushed += collision_resolve(terrain, &cache, boxes[i], (float3) { 0, 1, 0 }).hit_ground;
        }
        zox_tst_bench_add(&bench, get_time_ms() - begin, zox_tst_vq_places);
    }
    zox_tst_check(pushed == zox_tst_vq_places, "[%s] [%i] of [%i] sunk boxes were pushed up", what, pushed, zox_tst_vq_places);
    zox_tst_bench_log(&bench, what, "box");
}

static void zox_tst_perf_voxel_queries_check(ecs* world) {
    const entity ground = zox_tst_perf_terrain(world, zox_tst_perf_ground);
    const collision_terrain terrain = zox_tst_perf_terrain_data(world, ground);
    zox_tst_vq_solids(&terrain, "block_solid", (int3) { 1, 3, 1 }, (int3) { 6, 2, 1 });
    zox_tst_vq_solids(&terrain, "block_solid_next_chunk", (int3) { -1, 3, 1 }, (int3) { 0, 3, 1 });

    const entity flat = zox_tst_perf_terrain(world, zox_tst_perf_flat);
    const collision_terrain terrain_flat = zox_tst_perf_terrain_data(world, flat);
    static obb across[zox_tst_vq_places], stood[zox_tst_vq_places], sunk[zox_tst_vq_places], big[zox_tst_vq_places];
    const float3 half = { 0.2f, 0.4922f, 0.2f };
    uint seed = 77;
    for (int i = 0; i < zox_tst_vq_places; i++) {
        seed = seed * 1664525u + 1013904223u;
        const float x = -28 + 56.0f * (seed >> 16 & 1023) / 1024;
        seed = seed * 1664525u + 1013904223u;
        const float z = -28 + 56.0f * (seed >> 16 & 1023) / 1024;
        // the middle of a block, on the highest ground under its box
        const float2 at = { (floorf(x / zox_tst_tc_scale) + 0.5f) * zox_tst_tc_scale, (floorf(z / zox_tst_tc_scale) + 0.5f) * zox_tst_tc_scale };
        const float top = zox_tst_perf_top(at.x, at.y, zox_tst_perf_ground);
        const float3 place = { at.x, top + half.y, at.y };
        stood[i] = obb_aligned(place, half);
        sunk[i] = obb_aligned(float3_sub(place, (float3) { 0, 0.05f, 0 }), half);
        big[i] = obb_aligned((float3) { place.x, top + 1, place.z }, float3_single(1.24f));
        across[i] = obb_aligned((float3) { floorf(x) + 0.05f, 2 + half.y - 0.05f, floorf(z) + 0.05f }, half);
    }
    zox_tst_bench clear = { 0 }, sweep = { 0 };
    int blocked = 0, stopped = 0;
    for (int run = 0; run < zox_tst_vq_runs; run++) {
        blocked = stopped = 0;
        double begin = get_time_ms();
        for (int i = 0; i < zox_tst_vq_places; i++) {
            collision_chunk_cache cache = { 0 };
            blocked += collision_box_blocked(&terrain, &cache, stood[i], stood[i].centre);
        }
        zox_tst_bench_add(&clear, get_time_ms() - begin, zox_tst_vq_places);
        begin = get_time_ms();
        for (int i = 0; i < zox_tst_vq_places; i++) {
            collision_chunk_cache cache = { 0 };
            float distance = i % 3 == 1 ? -1 : 1;
            stopped += collision_sweep_axis(&terrain, &cache, stood[i].centre, half, i % 3, &distance);
        }
        zox_tst_bench_add(&sweep, get_time_ms() - begin, zox_tst_vq_places);
    }
    zox_tst_check(!blocked, "[%i] boxes stood on the ground are in it", blocked);
    zox_tst_check(stopped >= zox_tst_vq_places / 3, "only [%i] sweeps were stopped, a third are down into the ground", stopped);
    zox_tst_bench_log(&clear, "box_clear", "box");
    zox_tst_vq_push(&terrain, sunk, "push_out");
    zox_tst_vq_push(&terrain_flat, across, "push_out_4_blocks");
    zox_tst_bench_log(&sweep, "sweep", "metre moved");

    byte solid[256];
    zox_tst_bench table = { 0 };
    for (int run = 0; run < zox_tst_vq_runs; run++) {
        const double begin = get_time_ms();
        for (int i = 0; i < 1000; i++) {
            zox_tst_vq_table(world, terrain.blocks, solid);
        }
        zox_tst_bench_add(&table, get_time_ms() - begin, 1000);
    }
    zox_tst_bench_log(&table, "solid_table", "table");
    zox_tst_vq_cells(&terrain, solid, stood, "character");
    zox_tst_vq_cells(&terrain_flat, solid, across, "4_blocks");
    zox_tst_vq_cells(&terrain, solid, big, "large");
    zox_tst_perf("scratch_bytes", sizeof(collision_terrain) + sizeof(collision_chunk_cache) + sizeof(collision_result) + 2 * sizeof(obb),
        "bytes on a worker's stack a body, no heap");
}
