// tst: perf_voxel_queries, what a body asks of voxel chunks (terrain_collision_system's queries), each on its own
//  - its own terrain (frame.c), 8 x 8 chunks of 16 blocks: a floor, steps a block up on it and pillars (perf_ground)
//  - block_solid: a block's solidity (its chunk, its octree, its block's BlockCollider), in one chunk, and in turns
//      either side of a chunk's side (each a search for its chunk)
//  - box_clear: a character's box stood on the ground, in nothing; push_out: the same sunk a little, pushed out of it;
//      push_out_4_blocks: over where four blocks meet, in all of them;
//      sweep: moved a metre along an axis; at 1024 places
//  - two ways to read the solid blocks round a box, a character's, one over where four blocks meet and one 2.5m a side: as today
//      (cells_today), and one walk down
//      the octree from its root, a node of air or past the box left whole (cells_walk); each has to
//      count the same solid blocks. solid_table: what each voxel is to a body, of 64 blocks, once a run of bodies;
//      gather_body: the chunks round a character, once a body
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

// all of its chunks as a grid, gathered once: a query below costs what it asks alone (gather_body: what it costs a body)
static collider_grid3 zox_tst_vq_grid(ecs* world, entity terrain, byte cells[256], collider_tree3 trees[zox_tst_vq_side * zox_tst_vq_side]) {
    voxel_ground_cells(world, zox_get(zox_get_link(world, terrain, RealmLink), BlockLinks), cells);
    collider_grid3 grid = voxel_ground(world, terrain, cells);
    const int side = octree_size(grid.depth), half = zox_tst_vq_side / 2 * side;
    collider_grid3_hold(&grid, (int3) { -half, 0, -half }, (int3) { half - 1, side - 1, half - 1 }, 0);
    spinlock* locks[zox_tst_vq_side * zox_tst_vq_side];
    zox_octree_locks_read_end(locks, voxel_ground_trees(world, zox_get(terrain, ChunkLinks), &grid, trees, locks));    // nothing else runs
    return grid;
}

// top of the ground at a place
static float zox_tst_perf_top(float x, float z, zox_tst_tc_solid_fun is_solid) {
    int3 block = { (int) floorf(x / zox_tst_tc_scale), 15, (int) floorf(z / zox_tst_tc_scale) };
    while (block.y && !is_solid(block)) {
        block.y--;
    }
    return (block.y + 1) * zox_tst_tc_scale;
}

static int zox_tst_vq_cells_today(collider_grid3* grid, int3 from, int3 to) {
    int count = 0;
    int3 b;
    for (b.x = from.x; b.x <= to.x; b.x++) for (b.y = from.y; b.y <= to.y; b.y++) for (b.z = from.z; b.z <= to.z; b.z++) {
        count += collider_grid3_solid(grid, b);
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

static int zox_tst_vq_cells_walk(collider_grid3* grid, int3 from, int3 to) {
    const int length = octree_size(grid->depth);
    int count = 0;
    int3 c;
    for (c.x = from.x >> grid->depth; c.x <= to.x >> grid->depth; c.x++) for (c.y = from.y >> grid->depth; c.y <= to.y >> grid->depth; c.y++)
        for (c.z = from.z >> grid->depth; c.z <= to.z >> grid->depth; c.z++) {
            byte3 local;
            const int3 at = { c.x * length, c.y * length, c.z * length };
            const collider_tree3* tree = collider_grid3_tree(grid, at, &local);
            count += tree ? zox_tst_vq_walk(tree->root, grid->cells, length, at, from, to) : 0;
        }
    return count;
}

static byte zox_tst_perf_voxel_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_vq_cells(collider_grid3* grid, const obb* boxes, const char* name) {
    zox_tst_bench ways[2] = { { 0 } };
    int counts[2] = { 0 }, cells = 0;
    static int3 from[zox_tst_vq_places], to[zox_tst_vq_places];
    for (int i = 0; i < zox_tst_vq_places; i++) {
        collider_grid3_range(grid, &boxes[i], 0, &from[i], &to[i]);
        cells += (to[i].x - from[i].x + 1) * (to[i].y - from[i].y + 1) * (to[i].z - from[i].z + 1);
    }
    for (int run = 0; run < zox_tst_vq_runs; run++) {
        for (int way = 0; way < 2; way++) {
            counts[way] = 0;
            const double begin = get_time_ms();
            for (int loop = 0; loop < 4; loop++) for (int i = 0; i < zox_tst_vq_places; i++) {
                counts[way] += !way ? zox_tst_vq_cells_today(grid, from[i], to[i]) :
                    zox_tst_vq_cells_walk(grid, from[i], to[i]);
            }
            zox_tst_bench_add(&ways[way], get_time_ms() - begin, 4 * zox_tst_vq_places);
        }
    }
    const char* names[2] = { "today", "walk" };
    for (int way = 0; way < 2; way++) {
        char what[48], item[48];
        snprintf(what, sizeof(what), "cells_%s_%s", names[way], name);
        snprintf(item, sizeof(item), "box of [%.1f] blocks", (double) cells / zox_tst_vq_places);
        zox_tst_check(counts[way] == counts[0], "[%s] counted [%i] solid blocks, today's way [%i]", what, counts[way], counts[0]);
        zox_tst_bench_log(&ways[way], what, item);
    }
}

static void zox_tst_vq_solids(collider_grid3* grid, const char* what, int3 a, int3 b) {
    zox_tst_bench bench = { 0 };
    int solid = 0;
    for (int run = 0; run < zox_tst_vq_runs; run++) {
        solid = 0;
        const double begin = get_time_ms();
        for (int i = 0; i < 20000; i++) {
            const int3 at = i % 2 ? a : b;
            solid += collider_grid3_solid(grid, (int3) { at.x, at.y, at.z + i / 2 % 8 });
        }
        zox_tst_bench_add(&bench, get_time_ms() - begin, 20000);
    }
    zox_tst_check(solid == 20000, "[%s] [%i] of [20000] floor blocks were solid", what, solid);
    zox_tst_bench_log(&bench, what, "read");
}

// boxes sunk in the ground, each pushed out of it
static void zox_tst_vq_push(collider_grid3* grid, const obb* boxes, const char* what) {
    zox_tst_bench bench = { 0 };
    int pushed = 0;
    for (int run = 0; run < zox_tst_vq_runs; run++) {
        pushed = 0;
        const double begin = get_time_ms();
        for (int i = 0; i < zox_tst_vq_places; i++) {
            pushed += physics3_push_out(grid, boxes[i], (float3) { 0, 1, 0 }).hit_ground;
        }
        zox_tst_bench_add(&bench, get_time_ms() - begin, zox_tst_vq_places);
    }
    zox_tst_check(pushed == zox_tst_vq_places, "[%s] [%i] of [%i] sunk boxes were pushed up", what, pushed, zox_tst_vq_places);
    zox_tst_bench_log(&bench, what, "box");
}

static void zox_tst_perf_voxel_queries_check(ecs* world) {
    // both spawned before either is gathered: a new chunk moves the others' octrees
    const entity terrain = zox_tst_perf_terrain(world, zox_tst_perf_ground);
    const entity terrain_flat = zox_tst_perf_terrain(world, zox_tst_perf_flat);
    byte cells[256];
    collider_tree3 trees[zox_tst_vq_side * zox_tst_vq_side], flat_trees[zox_tst_vq_side * zox_tst_vq_side];
    collider_grid3 ground = zox_tst_vq_grid(world, terrain, cells, trees);
    zox_tst_vq_solids(&ground, "block_solid", (int3) { 1, 3, 1 }, (int3) { 6, 2, 1 });
    zox_tst_vq_solids(&ground, "block_solid_next_chunk", (int3) { -1, 3, 1 }, (int3) { 0, 3, 1 });

    collider_grid3 flat = zox_tst_vq_grid(world, terrain_flat, cells, flat_trees);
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
            blocked += collider_grid3_overlaps(&ground, stood[i], stood[i].centre, collider_cell_solid);
        }
        zox_tst_bench_add(&clear, get_time_ms() - begin, zox_tst_vq_places);
        begin = get_time_ms();
        for (int i = 0; i < zox_tst_vq_places; i++) {
            float distance = i % 3 == 1 ? -1 : 1;
            stopped += collider_grid3_sweep_axis(&ground, stood[i].centre, half, i % 3, &distance);
        }
        zox_tst_bench_add(&sweep, get_time_ms() - begin, zox_tst_vq_places);
    }
    zox_tst_check(!blocked, "[%i] boxes stood on the ground are in it", blocked);
    zox_tst_check(stopped >= zox_tst_vq_places / 3, "only [%i] sweeps were stopped, a third are down into the ground", stopped);
    zox_tst_bench_log(&clear, "box_clear", "box");
    zox_tst_vq_push(&ground, sunk, "push_out");
    zox_tst_vq_push(&flat, across, "push_out_4_blocks");
    zox_tst_bench_log(&sweep, "sweep", "metre moved");

    const BlockLinks* blocks = zox_get(zox_get_link(world, terrain, RealmLink), BlockLinks);
    const ChunkLinks* chunks = zox_get(terrain, ChunkLinks);
    zox_tst_bench table = { 0 }, gather = { 0 };
    int gathered = 0;
    for (int run = 0; run < zox_tst_vq_runs; run++) {
        double begin = get_time_ms();
        for (int i = 0; i < 1000; i++) {
            voxel_ground_cells(world, blocks, cells);
        }
        zox_tst_bench_add(&table, get_time_ms() - begin, 1000);
        gathered = 0;
        begin = get_time_ms();
        for (int i = 0; i < zox_tst_vq_places; i++) {
            collider_grid3 round = ground;
            int3 from, to;
            collider_grid3_range(&round, &stood[i], 0, &from, &to);
            const int held = collider_grid3_hold(&round, from, to, 1);
            collider_tree3 body_trees[held];
            spinlock* locks[held];
            zox_octree_locks_read_end(locks, voxel_ground_trees(world, chunks, &round, body_trees, locks));
            gathered += round.size.x * round.size.y * round.size.z;
        }
        zox_tst_bench_add(&gather, get_time_ms() - begin, zox_tst_vq_places);
    }
    char what[48];
    snprintf(what, sizeof(what), "body of [%.1f] chunks", (double) gathered / zox_tst_vq_places);
    zox_tst_bench_log(&gather, "gather_body", what);
    zox_tst_bench_log(&table, "solid_table", "table");
    zox_tst_vq_cells(&ground, stood, "character");
    zox_tst_vq_cells(&flat, across, "4_blocks");
    zox_tst_vq_cells(&ground, big, "large");
    zox_tst_perf("scratch_bytes", sizeof(collider_grid3) + 2 * sizeof(collider_tree3) + 2 * sizeof(physics3_box) + sizeof(physics3_push) + 2 * sizeof(obb),
        "bytes on a worker's stack a body, no heap");
}
