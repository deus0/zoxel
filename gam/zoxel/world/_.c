/*
 * +------------------------------------------------------+
 * | Zox Module: Zoxel World                              |
 * |                                                      |
 * |  Its realms' biomes, sun and music, the sky, towns   |
 * |                                                      |
 * +------------------------------------------------------+
 */
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif


void import_zoxel_world(ecs* world) {
    zox_module(zoxel_world);
    zox_systems_zoxel_world(world);
    zox_events_zoxel_world(world);
#ifdef zox_tests
    zox_tsts_zoxel_world(world);
#endif
}
