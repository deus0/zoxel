/*
 * +------------------------------------------------------+
 * | Zox Module: Caves                                    |
 * |                                                      |
 * |  Tunnels - Chambers - Cliffs - Depths - Formations   |
 * |                                                      |
 * |  Uses: Regions - Tunks - Chunks - Heights            |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *  A region plans its worms, long tunnels as segments with a radius (sys/spawn.c, fun/plan.c), joined to its
 *  neighbours' at points on their shared edges; chunks carve the segments reaching them as they generate
 *  (sys/chunks.c, fun/geometry.c). doc/modules/caves.md
 */
byte zox_disable_caves = 0;
#include "set/_.c"
#include "dat/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
// the test level (games/tst/level.c): solid ground
void zox_tst_level_caves() {
    zox_disable_caves = 1;
}
#endif

void import_caves(ecs* world) {
    zox_module(caves);
    zox_components_caves(world);
    zox_systems_caves(world);
    zox_prefabs_caves(world);
#ifdef zox_tests
    zox_tsts_caves();
    zox_tst_add_level(zox_tst_level_caves);
#endif
}
