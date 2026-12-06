/*
 * +------------------------------------------------------+
 * | Zox Module: Terrains                                 |
 * |                                                      |
 * |  Voxel and poly terrains                             |
 * |                                                      |
 * +------------------------------------------------------+
 */

#include "voxel/_.c"
#include "poly/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_terrains(ecs* world) {
    zox_module(terrains);
    zox_add_module(voxel_terrains);
    zox_add_module(poly_terrains);
#ifdef zox_tests
    zox_tsts_terrain_render(world);
#endif
}
