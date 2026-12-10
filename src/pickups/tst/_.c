#include "pop.c"
#include "timing.c"
#include "vox_item.c"

void zox_tsts_pickups(ecs* world) {
    zox_tsts_pickup_timing(world);
    zox_tsts_pop(world);
#ifndef zox_module_universe
    zox_tst_add("dropped_vox_item", zox_tst_dropped_vox_item_ready, zox_tst_dropped_vox_item_check, 30);
    zox_tst_set_setup("dropped_vox_item", zox_tst_void_setup, 1);
    zox_tst_set_app("dropped_vox_item");
#endif
}
