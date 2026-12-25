// game tests of xr: the simulator played as a player would, into a game (xr_play's flow, src/xr/tst/menu.c) or a
//  whole world; slow and broad, run by bsh/game_tests/run.sh, not the xr suite. The xr logic under them has its own
//  tests on fixtures (src/xr/tst: the body's on body_fixture.c, the huds' on huds_fixture.c)
#include "play.c"
#include "stick_world.c"
#include "frustum_world.c"
#include "play_dead.c"
#include "fall.c"
#include "navigator.c"
#include "action_select.c"
#include "actions.c"
#include "hand_rays.c"
#include "talk.c"
#include "talk_punch.c"
#include "menu_buttons.c"
#include "taskbar.c"
#include "perf_portals.c"
#ifdef zox_tests
#include "continue.c"     // load_games' saves (huds tests, zox_tests only)
#endif

void zox_tsts_zoxel_xr(ecs* world) {
    zox_tst_add("xr_play", zox_tst_xr_play_ready, zox_tst_xr_play_check, 120);
    zox_tst_set_setup("xr_play", zox_tst_xr_sim_setup, 1);
    zox_tst_set_game("xr_play");
    zox_tst_add("xr_stick_world", zox_tst_xr_stick_world_ready, zox_tst_xr_stick_world_check, 150);
    zox_tst_set_setup("xr_stick_world", zox_tst_xr_sim_setup, 1);
    zox_tst_set_game("xr_stick_world");
    zox_tst_add("xr_frustum_world", zox_tst_xr_frustum_world_ready, zox_tst_xr_frustum_world_check, 120);
    zox_tst_set_setup("xr_frustum_world", zox_tst_xr_sim_setup, 1);
    zox_tst_set_game("xr_frustum_world");
    zox_tst_add("xr_perf_portals", zox_tst_xr_perf_portals_ready, zox_tst_xr_perf_portals_check, 400);
    zox_tst_set_setup("xr_perf_portals", zox_tst_xr_sim_setup, 1);
    zox_tst_set_args("xr_perf_portals", "--novsync --window 1440x720");
    zox_tst_set_perf("xr_perf_portals");
    zox_tsts_xr_play_dead(world);
    zox_tsts_xr_fall(world);
    zox_tsts_xr_navigator(world);
    zox_tsts_xr_action_select(world);
    zox_tsts_xr_actions(world);
    zox_tsts_xr_hand_rays(world);
    zox_tsts_xr_talk(world);
    zox_tsts_xr_talk_punch(world);
    zox_tsts_xr_menu_buttons(world);
    zox_tsts_xr_taskbar(world);
#ifdef zox_tests
    zox_tsts_xr_continue(world);
#endif
}
