/*
 *  Quadtrees
 *
 *      - sparse 2D trees, the octrees' patterns with 4 children: a node is { void* ptr; byte value; }, ptr its 4
 *        children or none, a child's index is its x bit + y bit · 2 at that depth
 *      - plain c, no systems: maps over columns (tunk maps, doc/plans/tunk_quadtrees.md) declare their components
 *        with zoxc_quadtree / zoxd_quadtree; from_array / to_array convert to and from flat x + y · length arrays
 *      - packed ones have no pointers: a map made whole, read a cell at a time (zoxc_packed_quadtree)
 *
 * */
#include "fun/base.c"
#include "fun/root.c"
#include "fun/tree.c"
#include "fun/packed.c"
#include "com/quadtree.c"
#include "com/packed.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_quadtrees(ecs* world) {
    zox_module(quadtrees);
#ifdef zox_tests
    zox_tsts_quadtrees(world);
#endif
}
