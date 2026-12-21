/*
 * +------------------------------------------------------------------+
 * | Zox Module: Blocks                                                 |
 * |                                                                  |
 * |  Voxels - Materials - Faces - Properties - Block State             |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 * Used by:
 *
 *      - Chunks
 *      - Baked Vox Textures
 *
 * */
/*#define zox_blocks_dirty_start 1
#define zox_blocks_dirty_indexes 1
#define zox_blocks_dirty_tilemaps 2
#define zox_blocks_dirty_end 0*/

float block_place_range = 2;
byte block_depth = 4;
byte2 block_depth_limits = { 1, 6 };

// a realm's block models' and bodies' depth: a depth finer than Block Res, at most its finest (VR's 6: Block Res 6, its
//  hands close to the eyes); a model bigger than a block more (block_model_extra_depth)
static inline byte block_model_depth() {
    return block_depth + 1 < block_depth_limits.y ? block_depth + 1 : block_depth_limits.y;
}

#include "com/_.c"
#include "dat/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "blocks2/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_blocks(ecs* world) {
    zox_module(blocks);
    zox_components_blocks(world);
    zox_systems_blocks(world);
    spawn_prefabs_blocks(world);
    zox_add_module(blocks2);
#ifdef zox_tests
    zox_tsts_blocks();
#endif
}
