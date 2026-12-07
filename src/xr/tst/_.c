// tests: room scale (room.c), the simulator's (sim.c), its controllers on the 3D menus and into a game (menu.c); the shared maths are tested in cameras (cameras/tst/xr.c)
//  - tst/cube.c, math.c, opengl.c, test_cubes.c are the standalone app's (bsh/android/build.sh --testxr), not these
#include "sim.c"
#include "eyes.c"
#include "menu.c"
#include "room.c"
#include "body.c"
#include "lean.c"
#include "stick_world.c"
#include "stick.c"
#include "frustum.c"
#include "reach.c"
#include "options.c"
#include "grip.c"
#include "navigator.c"
#include "look_down.c"
#include "actions.c"
#ifdef zox_tests
#include "continue.c"     // load_games' saves (huds tests, zox_tests only)
#endif

void zox_tsts_xr(ecs* world) {
    zox_tsts_xr_room(world);
    zox_tsts_xr_frustum(world);
#ifndef zox_module_universe
    zox_tsts_xr_sim(world);
    zox_tsts_xr_menu(world);
    zox_tsts_xr_play(world);
    zox_tsts_xr_body(world);
    zox_tsts_xr_stick(world);
    zox_tsts_xr_lean(world);
    zox_tsts_xr_reach(world);
    zox_tsts_xr_options(world);
    zox_tsts_xr_grip(world);
    zox_tsts_xr_navigator(world);
    zox_tsts_xr_look_down(world);
    zox_tsts_xr_actions(world);
    zox_tsts_xr_huds(world);
    zox_tsts_xr_stats(world);
    zox_tsts_xr_actionbar(world);
    zox_tsts_xr_window_follow(world);
    zox_tsts_xr_billboards(world);
    zox_tsts_xr_pointing(world);
    static const char* app_tests[] = {
        "xr_actionbar", "xr_actions", "xr_billboards", "xr_grip", "xr_huds", "xr_look_down", "xr_menu",
        "xr_options", "xr_pointing", "xr_reach", "xr_sim_eyes", "xr_stats", "xr_stick", "xr_window_follow",
    };
    for (uint i = 0; i < sizeof(app_tests) / sizeof(*app_tests); i++) {
        zox_tst_set_app(app_tests[i]);
    }
#ifdef zox_tests
    zox_tsts_xr_continue(world);
    zox_tst_set_app("xr_continue");
#endif
#endif
}
