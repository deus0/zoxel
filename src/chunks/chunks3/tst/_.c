#include "node.c"
#include "safety.c"
#include "positions.c"
#include "io.c"
#include "block_shifts.c"
#include "debug_octree.c"
#include "combine_colors.c"

void zox_tests_chunks3(ecs* world) {
    // test_nodes(world, 1000, 5);
    // TODO: Make test crash it without safety locks
    // TODO: Detect corruption properly
    // A/B Testing for VoxelNodeLocks
#ifdef zox_tests_chunks3_safety  // a stress test, off (zox_tests is every test build)
    zox_tst_chunks3_safety(world);
#endif
}
