// game tests of items: they play the game (the player, controllers/tst)
#include "all_given.c"
#include "item_names.c"

void zox_tsts_zoxel_items(ecs* world) {
    zox_tsts_all_items(world);
    zox_tst_add("item_names", zox_tst_item_names_ready, zox_tst_item_names_check, 120);
    zox_tst_set_app("item_names");
}
