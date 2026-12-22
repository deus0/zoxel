// game tests of stats: they play the game (the player, controllers/tst)
#include "id_window.c"
#include "statbars_hide.c"
#include "player_respawn.c"
#include "icon_overlays.c"

void zox_tsts_zoxel_stats(ecs* world) {
    zox_tst_add("id_window", zox_tst_id_window_ready, zox_tst_id_window_check, 120);
    zox_tst_set_setup("id_window", zox_tst_level_setup, 0);
    zox_tst_set_app("id_window");
    zox_tst_add("statbars_hide", zox_tst_statbars_hide_ready, zox_tst_statbars_hide_check, 120);
    zox_tst_set_setup("statbars_hide", zox_tst_level_setup, 0);
    zox_tst_set_app("statbars_hide");
    zox_tst_add("stat_icon_overlays", zox_tst_stat_icon_overlays_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_setup("stat_icon_overlays", zox_tst_void_setup, 1);
    zox_tst_set_app("stat_icon_overlays");
    zox_tst_add("player_respawn", zox_tst_player_respawn_ready, zox_tst_player_respawn_check, 120);
    zox_tst_set_setup("player_respawn", zox_tst_level_setup, 0);
    zox_tst_add("coop_respawn", zox_tst_player_respawn_ready, zox_tst_player_respawn_check, 120);
    zox_tst_set_setup("coop_respawn", zox_tst_coop_respawn_setup, 0);
    zox_tst_set_app("player_respawn");
    zox_tst_set_app("coop_respawn");
    zox_tst_add("far_respawn", zox_tst_far_respawn_ready, zox_tst_far_respawn_check, 120);
    zox_tst_set_setup("far_respawn", zox_tst_level_setup, 0);
    zox_tst_set_app("far_respawn");
    zox_tst_add("xr_respawn", zox_tst_xr_respawn_ready, zox_tst_xr_respawn_check, 120);
    zox_tst_set_setup("xr_respawn", zox_tst_xr_sim_setup, 0);
    zox_tst_set_game("xr_respawn");
}
