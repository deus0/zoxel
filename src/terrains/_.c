/*
 * +------------------------------------------------------+
 * | Zox Module: Terrains                                 |
 * |                                                      |
 * |  Voxel, poly and tile terrains                       |
 * |                                                      |
 * +------------------------------------------------------+
 */

#include "voxel/_.c"
#include "poly/_.c"
#include "tiles/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_terrains(ecs* world) {
    zox_module(terrains);
    zox_launch_help("Game",
        "        --tiny              terrain stream distance 3, height 3\n"
        "        --medium            terrain stream distance 6, height 3\n"
        "        --large             terrain stream distance 12, height 4\n"
        "        --vertical <n>      terrain stream height n, the land scaled with it\n");
    zox_add_module(voxel_terrains);
    zox_add_module(poly_terrains);
    zox_add_module(tile_terrains);
#ifdef zox_tests
    zox_tsts_terrain_render(world);
    zox_tsts_mesh_fade(world);
#endif
}
