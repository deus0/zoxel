/*
 * +------------------------------------------------------+
 * | Zox Module: Chunks3                                  |
 * |                                                      |
 * |  Octrees - Neighbours - Lods - Spatial - Chunk       |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *      - core voxel code
 *      - octree node, goes down n levels
 *      - drawn by meshing3, nothing here knows of meshes
 *
 * */
#include "set/_.c"
#include "com/_.c"
#include "dat/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "io/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif
#ifndef zox_disable_net
    #include "net/_.c"
#endif

void import_chunks3(ecs* world) {
    zox_module(chunks3);
    zox_components_chunks3(world);
    zox_systems_chunks3(world);
    zox_systems_chunksio(world);
    spawn_prefabs_chunks(world);
#ifdef zox_tests
    zox_tests_chunks3(world);
    zox_tsts_chunks3_positions();
    zox_tsts_chunks3_io();
    zox_tsts_block_shifts();
    zox_tsts_chunks3_debug_octree();
    zox_tsts_combine_colors();
    zox_tsts_combine_locks(world);
#endif
#ifndef zox_disable_net
    zox_add_module(chunks3net);
#endif
}
