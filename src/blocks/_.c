/*
 * zoxel's blocks: what this game makes of the engine's blocks and block graphs (doc/patterns/blocks.md)
 *
 *  - ins/ a block a file: its realm spawn, its graph and palette if only this game draws it
 *  - sys/ spawns them, a realm's (realm.c) and each biome's (biome.c), in order: a block's index its place
 *  - their graphs built once at the game's import (spawn_zoxel_block_graphs)
 */
#include "set/_.c"
#include "fun/home.c"
#include "fun/motifs.c"
#include "fun/variants.c"
#include "fun/mossy.c"
#include "fun/dungeon.c"
#include "ins/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif


#ifdef zox_tests
// the test level (games/tst/level.c): one of each block and grass, a realm's 800 textures and models took 4 seconds
static void zox_tst_level_zoxel_blocks() {
    zox_tst_zoxel_family = 1;
    grass_variants = 1;
    zoxel_tree_variants = 1;
}
#endif

void import_zoxel_blocks(ecs* world) {
    zox_module(zoxel_blocks);
    zox_systems_zoxel_blocks(world);
    spawn_zoxel_block_graphs(world);    // before a realm spawns them
#ifdef zox_tests
    zox_tsts_zoxel_blocks(world);
    zox_tst_add_level(zox_tst_level_zoxel_blocks);
#endif
}
