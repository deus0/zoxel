#include "all.c"
#ifdef zox_tests
#include "furniture.c"
#include "furniture_fillers.c"
#include "vode_links.c"
#include "vode_links_stream.c"
#include "vode_edits_perf.c"
#include "ground_removed.c"
#include "item_sizes.c"
#include "held_grip.c"

#include "block_data_queue.c"
#include "bite_hitch.c"
#include "quantity_zero.c"
#include "drink_sips.c"
#include "names.c"
#include "all_given.c"
#include "item_graph.c"
#include "icon_tooltip.c"

void zox_tsts_items(ecs* world) {
#ifndef zox_module_universe
    // in items' own build ground_removed crashes and furniture_fillers' breaks leave their fillers: app for now
    zox_tsts_furniture(world);
    zox_tsts_furniture_fillers(world);
    zox_tsts_ground_removed(world);
    zox_tsts_vode_links(world);
    zox_tsts_vode_links_stream(world);
    zox_tsts_perf_vode_edits(world);
    static const char* app_tests[] = { "furniture_fillers", "furniture_place", "ground_removed", "vode_links_unload", "vode_links_stream", "perf_vode_edits",
        "vode_edits_stress" };
    for (uint i = 0; i < sizeof(app_tests) / sizeof(*app_tests); i++) {
        zox_tst_set_app(app_tests[i]);
    }
    zox_tst_set_args("furniture_fillers", "--window 128x128");
    zox_tst_set_args("furniture_place", "--window 128x128");
    zox_tst_set_args("ground_removed", "--window 128x128");
    zox_tst_set_args("vode_links_unload", "--window 128x128");
    zox_tst_set_args("vode_links_stream", "--window 128x128");
    zox_tst_set_args("perf_vode_edits", "--window 128x128");
    zox_tst_set_args("vode_edits_stress", "--window 128x128");
#endif
    zox_tsts_item_sizes(world);
    zox_tsts_held_grip(world);
    zox_tsts_bite_hitch(world);
    zox_tsts_block_data_queue(world);
    zox_tsts_item_names_case(world);
    zox_tsts_all_given(world);
    zox_tsts_item_graph(world);
    zox_tsts_icon_tooltip(world);
    zox_tst_add("quantity_zero_swing", zox_tst_quantity_zero_ready, zox_tst_quantity_zero_check, 20);
    zox_tst_set_setup("quantity_zero_swing", NULL, 1);
    zox_tst_add("drink_sips", zox_tst_drink_sips_ready, zox_tst_drink_sips_check, 20);
    zox_tst_set_setup("drink_sips", NULL, 1);
}
#endif
