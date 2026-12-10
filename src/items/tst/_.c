#include "all.c"
#ifdef zox_tests
#include "furniture.c"
#include "furniture_fillers.c"
#include "ground_removed.c"
#include "item_sizes.c"

#include "block_data_queue.c"
#include "bite_hitch.c"
#include "quantity_zero.c"
#include "all_given.c"
#include "item_names.c"

void zox_tsts_items(ecs* world) {
#ifndef zox_module_universe
    zox_tsts_furniture(world);
    zox_tsts_furniture_fillers(world);
    zox_tsts_ground_removed(world);
    zox_tsts_item_sizes(world);
    zox_tsts_bite_hitch(world);
    static const char* app_tests[] = { "bite_hitch", "furniture_fillers", "furniture_place", "ground_removed", "item_sizes" };
    for (uint i = 0; i < sizeof(app_tests) / sizeof(*app_tests); i++) {
        zox_tst_set_app(app_tests[i]);
    }
#endif
    zox_tsts_block_data_queue(world);
    zox_tst_add("quantity_zero_swing", zox_tst_quantity_zero_ready, zox_tst_quantity_zero_check, 20);
    zox_tst_set_setup("quantity_zero_swing", NULL, 1);
#ifndef zox_module_universe
    zox_tsts_all_items(world);
    zox_tst_add("item_names", zox_tst_item_names_ready, zox_tst_item_names_check, 120);
    zox_tst_set_app("item_names");
#endif
}
#endif
