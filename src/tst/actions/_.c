// game tests of actions: they play the game (the player, controllers/tst)
#include "held_item.c"
#include "held_sword.c"
#include "held_view.c"
#include "eat_swing.c"
#include "drink_swing.c"
#include "place_hit.c"
#include "perf_place.c"
#include "castbar.c"
#include "bone_rebuild.c"
#include "mirror_hat.c"
#include "move_views.c"
#include "portal_walk.c"
#include "portal_far.c"       // in its room
#include "portal_saves.c"     // too
#include "perf_portals.c"     // too
#include "portal_town.c"      // its looks and shots
#include "zoxball_throw.c"
#include "pals_journey.c"
#include "pals_window.c"
#include "pal_bar.c"
#include "perf_pals.c"

void zox_tsts_zoxel_actions(ecs* world) {
    zox_tsts_held_item(world);
    zox_tsts_held_sword(world);
    zox_tsts_move_views(world);
    zox_tst_add("held_view", zox_tst_held_view_ready, zox_tst_held_view_check, 120);
    zox_tst_set_args("held_view", "--window 128x128");
    zox_tst_set_setup("held_view", zox_tst_void_setup, 1);    // the body alone, in the void
    zox_tsts_eat_swing(world);
    zox_tsts_drink_swing(world);
    zox_tsts_place_hit(world);
    zox_tsts_perf_place(world);
    zox_tsts_castbar(world);
    zox_tsts_bone_rebuild(world);
    zox_tst_add("mirror_hat", zox_tst_mirror_hat_ready, zox_tst_mirror_hat_check, 60);
    zox_tst_set_args("mirror_hat", "--window 128x128");
    zox_tst_set_setup("mirror_hat", zox_tst_void_setup, 1);
    zox_tst_add("portal_walk", zox_tst_portal_walk_ready, zox_tst_portal_walk_check, 150);
    zox_tst_set_setup("portal_walk", zox_tst_level_setup, 0);
    zox_tst_add("portal_far", zox_tst_portal_far_ready, zox_tst_portal_far_check, 90);
    zox_tst_set_setup("portal_far", zox_tst_portal_far_setup, 0);
    zox_tst_add("portal_saves", zox_tst_portal_saves_ready, zox_tst_portal_saves_check, 150);
    zox_tst_set_setup("portal_saves", zox_tst_player_game_saves_setup, 1);
    zox_tst_add("portal_town", zox_tst_portal_town_ready, zox_tst_portal_town_check, 240);
    zox_tst_add("zoxball_throw", zox_tst_zoxball_throw_ready, zox_tst_zoxball_throw_check, 180);
    zox_tst_set_setup("zoxball_throw", zox_tst_level_setup, 0);
    zox_tst_add("pals_journey", zox_tst_pals_journey_ready, zox_tst_pals_journey_check, 240);
    zox_tst_set_setup("pals_journey", zox_tst_pals_journey_setup, 1);
    zox_tst_add("pals_window", zox_tst_pals_window_ready, zox_tst_pals_window_check, 180);
    zox_tst_add("pal_bar", zox_tst_pal_bar_ready, zox_tst_pal_bar_check, 180);
    zox_tst_set_setup("pals_window", zox_tst_level_setup, 0);
    zox_tst_set_setup("pal_bar", zox_tst_level_setup, 0);
    // whole games played: by hand, as pals are worked on; their logic's in the module's own (pals/tst)
    zox_tst_set_manual("zoxball_throw");
    zox_tst_set_manual("pals_journey");
    zox_tst_set_manual("pals_window");
    zox_tst_set_manual("pal_bar");
    zox_tst_add("perf_pals", zox_tst_perf_pals_ready, zox_tst_perf_pals_check, 180);
    zox_tst_set_setup("perf_pals", zox_tst_level_setup, 0);
    zox_tst_set_args("perf_pals", "--novsync");
    zox_tst_set_perf("perf_pals");
    zox_tst_add("perf_portals", zox_tst_perf_portals_ready, zox_tst_perf_portals_check, 400);
    zox_tst_set_setup("perf_portals", zox_tst_level_setup, 0);
    zox_tst_set_args("perf_portals", "--novsync");
    zox_tst_set_perf("perf_portals");
    static const char* app_tests[] = {
        "bone_rebuild", "castbar", "drink_swing", "eat_swing", "held_block", "held_item", "held_sword", "held_view",
        "mirror_hat", "pal_bar", "pals_journey", "pals_window", "portal_far", "portal_saves", "portal_town", "portal_walk",
        "zoxball_throw",
    };
    for (uint i = 0; i < sizeof(app_tests) / sizeof(*app_tests); i++) {
        zox_tst_set_app(app_tests[i]);
    }
    // 15 to 60 seconds each: by hand, not in ci (doc/engine/tests.md, Manual tests)
    zox_tst_set_manual("portal_walk");
    zox_tst_set_manual("portal_far");
    zox_tst_set_manual("portal_saves");
    zox_tst_set_manual("portal_town");
}
