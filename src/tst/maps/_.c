// game tests of maps: zoxel's big map in a played game
#include "big_map.c"

void zox_tsts_zoxel_maps(ecs* world) {
    (void) world;
    zox_tst_add("big_map", zox_tst_big_map_ready, zox_tst_big_map_check, 180);
    zox_tst_set_game("big_map");
}
