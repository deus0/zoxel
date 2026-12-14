// game tests of huds: they play the game (the player, controllers/tst)
#include "load_lids.c"
#include "pause_menu.c"
#include "town_enter.c"
#include "ui3_occlusion.c"
#include "ui3_overlap.c"
#include "navigator.c"
#include "coop.c"
#include "realm_style.c"

void zox_tsts_zoxel_huds(ecs* world) {
    zox_tst_add("pause_menu", zox_tst_pause_menu_ready, zox_tst_pause_menu_check, 60);
    zox_tst_set_setup("pause_menu", zox_tst_void_setup, 1);
    zox_tsts_huds_load_lids();
    zox_tsts_town_enter(world);
    zox_tsts_coop(world);
    zox_tst_set_app("coop_billboards");
    zox_tst_set_app("coop_saves");
    zox_tsts_ui3_occlusion(world);
    zox_tsts_ui3_overlap(world);
    zox_tst_add("realm_style_preview", zox_tst_realm_style_preview_ready, zox_tst_realm_style_preview_check, 60);
    zox_tst_huds_set_app("realm_style_preview");
    zox_tst_add("navigator", zox_tst_navigator_ready, zox_tst_navigator_check, 180);
    // game flow, failing (doc/todo/bugs.md, Game tests to reduce): a game test till its check has a minimal test
    zox_tst_set_game("navigator");
    zox_tst_set_setup("navigator", zox_tst_level_setup, 0);
    static const char* app_tests[] = { "pause_menu", "ui3_occlusion", "ui3_overlap" };
    for (uint i = 0; i < sizeof(app_tests) / sizeof(*app_tests); i++) {
        zox_tst_set_app(app_tests[i]);
    }
}
