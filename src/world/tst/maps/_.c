// zoxel's big map in a played game, pictures to look at (its checks are src/maps/tst's)
#include "big_map.c"

void zox_tsts_zoxel_maps(ecs* world) {
    (void) world;
    zox_tst_add("big_map", zox_tst_big_map_ready, zox_tst_big_map_check, 180);
    zox_tst_set_tool("big_map");
}
