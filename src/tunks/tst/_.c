#include "maps.c"

// tst: tunk_map_colors, a tunk's top down colours: each column's first block from the top, shaded by its height
//  - bare: a realm with 2 coloured blocks, its terrain, a tunk with a stack of 2 chunks (depth 2, 4 a side)
//  - columns: one with a block low in the bottom chunk, one with a block under another higher in the top chunk, one empty
//  - checks: each column is its top block's colour times (height / the stack's height + boost), empty is black;
//      not made while the tunk generates; made once (a second call keeps them)
static const color zox_tst_tunk_block_colors[2] = { { 200, 40, 40, 255 }, { 40, 40, 200, 255 } };
#define zox_tst_tunk_depth 2
#define zox_tst_tunk_side 4

static entity zox_tst_tunk_chunk(ecs* world) {
    const entity chunk = zox_new();
    zox_add(chunk, VoxelNode);
    zox_setv(chunk, NodeDepth, zox_tst_tunk_depth);
    return chunk;
}

static void zox_tst_tunk_voxel(ecs* world, entity chunk, byte3 position, byte value) {
    VoxelNode* node = zox_getm(chunk, VoxelNode);
    set_VoxelNode(node, zox_tst_tunk_depth, position, value);
}

static color zox_tst_tunk_expected(byte block, int height) {
    return color_multiply_float(zox_tst_tunk_block_colors[block - 1], height / (float) zox_tst_tunk_side + tunk_map_color_boost);
}

static byte zox_tst_tunk_map_colors_ready(ecs* world) {
    const entity realm = zox_new();
    BlockLinks blocks = (BlockLinks) { 0 };
    initialize_BlockLinks(&blocks, 2);
    for (int k = 0; k < 2; k++) {
        blocks.value[k] = zox_new();
        zox_setv(blocks.value[k], Color, zox_tst_tunk_block_colors[k]);
    }
    zox_set_ptr(realm, BlockLinks, blocks);
    dispose_BlockLinks(&blocks);
    const entity terrain = zox_new();
    zox_set_parent(world, terrain, realm);
    const entity bottom = zox_tst_tunk_chunk(world), top = zox_tst_tunk_chunk(world);
    zox_tst_tunk_voxel(world, bottom, (byte3) { 0, 0, 0 }, 1);  // column 0,0: block 1 at height 0
    zox_tst_tunk_voxel(world, bottom, (byte3) { 1, 2, 1 }, 1);  // column 1,1: block 1 at 2, under block 2 at 7
    zox_tst_tunk_voxel(world, top, (byte3) { 1, 3, 1 }, 2);
    const entity tunk = zox_new();
    zox_set_parent(world, tunk, terrain);
    zox_add(tunk, Tunk);
    zox_add(tunk, TunkMapColors);
    Chunk3Stack stack = (Chunk3Stack) { 0 };
    initialize_Chunk3Stack(&stack, 2);
    stack.value[0] = bottom;
    stack.value[1] = top;
    zox_set_ptr(tunk, Chunk3Stack, stack);
    dispose_Chunk3Stack(&stack);
    zox_add(tunk, Generating);
    zox_tst_check(!tunk_map_colors(world, tunk) && !zox_get(tunk, TunkMapColors)->length, "made colours while it generates");
    zox_remove(tunk, Generating);
    zox_tst_check(tunk_map_colors(world, tunk), "made no colours");
    const TunkMapColors* colors = zox_get(tunk, TunkMapColors);
    zox_tst_check(colors->length == zox_tst_tunk_side * zox_tst_tunk_side, "[%i] colours, not a side squared", colors->length);
    if (colors->length != zox_tst_tunk_side * zox_tst_tunk_side) {
        return 1;
    }
    const struct { int x, z; color expected; } columns[] = {
        { 0, 0, zox_tst_tunk_expected(1, 0) },
        { 1, 1, zox_tst_tunk_expected(2, 7) },
        { 2, 3, color_multiply_float(color_black, 255 / (float) zox_tst_tunk_side + tunk_map_color_boost) },
    };
    for (uint i = 0; i < sizeof(columns) / sizeof(*columns); i++) {
        const color c = colors->value[columns[i].x + columns[i].z * zox_tst_tunk_side], e = columns[i].expected;
        zox_tst_check(c.r == e.r && c.g == e.g && c.b == e.b, "column [%i %i] is [%i %i %i], not [%i %i %i]",
            columns[i].x, columns[i].z, c.r, c.g, c.b, e.r, e.g, e.b);
    }
    // made once: changed colours are kept, not made again
    zox_getm(tunk, TunkMapColors)->value[0] = color_white;
    zox_tst_check(tunk_map_colors(world, tunk) && zox_get(tunk, TunkMapColors)->value[0].r == 255, "its colours were made again");
    return 1;
}

static void zox_tst_tunk_map_colors_check(ecs* world) {
    (void) world;
}

void zox_tsts_tunks() {
    zox_tst_add("tunk_map_read", zox_tst_tunk_map_read_ready, zox_tst_tunk_map_read_check, 30);
    zox_tst_add("tunk_map_colors", zox_tst_tunk_map_colors_ready, zox_tst_tunk_map_colors_check, 10);
    zox_tst_set_setup("tunk_map_colors", NULL, 1);
}
