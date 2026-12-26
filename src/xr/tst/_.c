// tests: room scale (room.c), the simulator's eyes (eye_shapes.c), its controllers on the 3D menus (menu.c), the body on its
//  fixture (body_fixture.c: no game), the huds in play on it (huds_fixture.c); the shared maths are tested in
//  cameras (cameras/tst/xr.c)
//  - the flows played into a game or a whole world are game tests (gam/zoxel/tst/xr), entering by xr_play's flow here
//  - tst/cube.c, math.c, opengl.c, test_cubes.c are the standalone app's (bsh/android/build.sh --testxr), not these
#include "sim.c"
#include "eye_shapes.c"
#include "multiview.c"
#include "post.c"
#include "post_targets.c"
#include "eyes.c"
#include "menu.c"
#include "room.c"
#include "body_fixture.c"
#include "huds_fixture.c"
#include "body.c"
#include "lean.c"
#include "lean_step.c"
#include "stick.c"
#include "wall_lids.c"
#include "frustum.c"
#include "reach.c"
#include "hand_point.c"
#include "hand_axes.c"
#include "hand_rest.c"
#include "ghost_hand.c"
#include "options.c"
#include "grip.c"
#include "look_down.c"
#include "head_frame.c"
#include "huds.c"
#include "list_scroll.c"
#include "door.c"           // its helpers the debug module's control tests use; xr_door a game test
#include "terminal.c"
#include "liquid.c"
#include "portals.c"
#include "portal_walk.c"
#include "npc_defaults.c"
#include "ui_over.c"
#include "ui_steady.c"
#include "fps.c"
#include "gizmo_hands.c"
#include "wrist_stats.c"
#include "game_windows.c"
#include "icons.c"

void zox_tsts_xr(ecs* world) {
    zox_tsts_xr_room(world);
    zox_tsts_xr_frustum(world);
#ifndef zox_module_universe
    zox_tsts_xr_eye_shapes(world);
    zox_tsts_xr_multiview(world);
    zox_tsts_xr_post(world);
    zox_tsts_xr_post_targets(world);
    zox_tsts_xr_menu(world);
    zox_tsts_xr_menu_hands(world);
    zox_tsts_xr_body(world);
    zox_tsts_xr_stick(world);
    zox_tsts_xr_wall_lids(world);
    zox_tsts_xr_lean(world);
    zox_tsts_xr_lean_step(world);
    zox_tsts_xr_reach(world);
    zox_tsts_xr_hand_point(world);
    zox_tsts_xr_hand_axes(world);
    zox_tsts_xr_hand_rest(world);
    zox_tsts_xr_ghost_hand(world);
    zox_tsts_xr_options(world);
    zox_tsts_xr_grip(world);
    zox_tsts_xr_look_down(world);
    zox_tsts_xr_head_frame(world);
    zox_tsts_xr_list_scroll(world);
    zox_tsts_xr_door(world);
    zox_tsts_xr_huds(world);
    zox_tsts_xr_wrist_stats(world);
    zox_tsts_xr_game_windows(world);
    zox_tsts_xr_actionbar(world);
    zox_tsts_xr_window_follow(world);
    zox_tsts_xr_billboards(world);
    zox_tsts_xr_pointing(world);
    zox_tsts_xr_terminal(world);
    zox_tsts_xr_liquid(world);
    zox_tsts_xr_portals(world);
    zox_tsts_xr_portal_walk(world);
    zox_tsts_xr_npc_defaults(world);
    zox_tsts_xr_ui_over(world);
    zox_tsts_xr_ui_steady(world);
    zox_tsts_xr_fps(world);
    zox_tsts_xr_gizmo_hands(world);
    zox_tsts_xr_icons(world);
    static const char* app_tests[] = {
        "xr_actionbar", "xr_body", "xr_billboards", "xr_grip", "xr_head_frame", "xr_huds", "xr_look_down", "xr_lean", "xr_lean_step", "xr_menu", "xr_menu_hands",
        "xr_options", "xr_pointing", "xr_reach", "xr_hand_point", "xr_hand_axes", "xr_hand_rest", "xr_ghost_hand", "xr_multiview", "xr_multiview_nopost", "xr_post", "xr_portals", "xr_portal_walk", "xr_post_targets", "xr_stick", "xr_terminal", "xr_wall_lids", "xr_window_follow", "xr_wrist_stats",
        "xr_ui_over", "xr_ui_over_nopost", "xr_ui_steady", "xr_fps", "xr_one_window", "xr_one_window_closed", "xr_menus_actionbar", "xr_pointer_triggers", "xr_gizmo_hands", "xr_icons",
    };
    for (uint i = 0; i < sizeof(app_tests) / sizeof(*app_tests); i++) {
        zox_tst_set_app(app_tests[i]);
    }
#endif
}
