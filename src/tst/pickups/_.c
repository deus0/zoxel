// game tests of pickups: they play the game (the player, controllers/tst)
#include "vox_item.c"

void zox_tsts_zoxel_pickups(ecs* world) {
    (void) world;
    zox_tst_add("dropped_vox_item", zox_tst_dropped_vox_item_ready, zox_tst_dropped_vox_item_check, 30);
    zox_tst_set_setup("dropped_vox_item", zox_tst_void_setup, 1);
    zox_tst_set_app("dropped_vox_item");
}
