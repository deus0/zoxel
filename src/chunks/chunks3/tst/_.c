#include "node.c"
#include "safety.c"
#include "positions.c"
#include "io.c"
#include "block_shifts.c"
#include "block_data.c"
#include "debug_octree.c"
#include "combine_colors.c"
#include "combine_many_parts.c"
#include "combine_locks.c"
#include "chunk_places.c"
#include "chunk_distances.c"
#include "active_octree_file.c"

void zox_tests_chunks3(ecs* world) {
    zox_tst_add("block_data_find", zox_tst_block_data_find_ready, zox_tst_block_data_find_check, 10);
    zox_tst_set_setup("block_data_find", NULL, 1);
    zox_tst_add("chunk_places", zox_tst_chunk_places_ready, zox_tst_chunk_places_check, 10);
    zox_tst_set_setup("chunk_places", NULL, 1);
    zox_tst_add("chunk_distances", zox_tst_chunk_distances_ready, zox_tst_chunk_distances_check, 10);
    zox_tst_set_setup("chunk_distances", NULL, 1);
    zox_tst_add("active_octree_file", zox_tst_active_octree_file_ready, zox_tst_active_octree_file_check, 10);
    zox_tst_set_setup("active_octree_file", NULL, 1);
    // test_nodes(world, 1000, 5);
    // TODO: Make test crash it without safety locks
    // TODO: Detect corruption properly
    // A/B Testing for VoxelNodeLocks
#ifdef zox_tests_chunks3_safety  // a stress test, off (zox_tests is every test build)
    zox_tst_chunks3_safety(world);
#endif
}
