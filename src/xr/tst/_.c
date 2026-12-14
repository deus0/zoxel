// tests: room scale (room.c), the simulator's (sim.c), its controllers on the 3D menus and into a game (menu.c); the shared maths are tested in cameras (cameras/tst/xr.c)
//  - tst/cube.c, math.c, opengl.c, test_cubes.c are the standalone app's (bsh/android/build.sh --testxr), not these
#include "sim.c"
#include "multiview.c"
#include "post.c"
#include "post_targets.c"
#include "eyes.c"
#include "menu.c"
#include "room.c"
#include "body.c"
#include "lean.c"
#include "lean_step.c"
#include "play_dead.c"
#include "stick_world.c"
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
#include "navigator.c"
#include "look_down.c"
#include "actions.c"
#include "action_select.c"
#include "talk_punch.c"
#include "menu_buttons.c"
#include "hand_rays.c"
#include "list_scroll.c"
#include "door.c"
#include "terminal.c"
#include "talk.c"
#include "taskbar.c"
#include "liquid.c"
#include "npc_defaults.c"
#include "ui_over.c"
#include "ui_steady.c"
#include "fps.c"
#include "gizmo_hands.c"
#include "wrist_stats.c"
#include "game_windows.c"
#ifdef zox_tests
#include "continue.c"     // load_games' saves (huds tests, zox_tests only)
#endif

void zox_tsts_xr(ecs* world) {
    zox_tsts_xr_room(world);
    zox_tsts_xr_frustum(world);
#ifndef zox_module_universe
    zox_tsts_xr_sim(world);
    zox_tsts_xr_multiview(world);
    zox_tsts_xr_post(world);
    zox_tsts_xr_post_targets(world);
    zox_tsts_xr_menu(world);
    zox_tsts_xr_menu_hands(world);
    zox_tsts_xr_play(world);
    zox_tsts_xr_body(world);
    zox_tsts_xr_stick(world);
    zox_tsts_xr_wall_lids(world);
    zox_tsts_xr_lean(world);
    zox_tsts_xr_lean_step(world);
    zox_tsts_xr_play_dead(world);
    zox_tsts_xr_reach(world);
    zox_tsts_xr_hand_point(world);
    zox_tsts_xr_hand_axes(world);
    zox_tsts_xr_hand_rest(world);
    zox_tsts_xr_ghost_hand(world);
    zox_tsts_xr_options(world);
    zox_tsts_xr_grip(world);
    zox_tsts_xr_navigator(world);
    zox_tsts_xr_look_down(world);
    zox_tsts_xr_actions(world);
    zox_tsts_xr_action_select(world);
    zox_tsts_xr_talk_punch(world);
    zox_tsts_xr_menu_buttons(world);
    zox_tsts_xr_hand_rays(world);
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
    zox_tsts_xr_talk(world);
    zox_tsts_xr_liquid(world);
    zox_tsts_xr_npc_defaults(world);
    zox_tsts_xr_ui_over(world);
    zox_tsts_xr_ui_steady(world);
    zox_tsts_xr_fps(world);
    zox_tsts_xr_taskbar(world);
    zox_tsts_xr_gizmo_hands(world);
    static const char* app_tests[] = {
        "xr_actionbar", "xr_actions", "xr_hand_rays", "xr_billboards", "xr_door", "xr_door_down", "xr_grip", "xr_huds", "xr_look_down", "xr_lean_step", "xr_menu", "xr_menu_hands",
        "xr_options", "xr_pointing", "xr_reach", "xr_hand_point", "xr_hand_axes", "xr_hand_rest", "xr_ghost_hand", "xr_sim_eyes", "xr_multiview", "xr_post", "xr_post_targets", "xr_stick", "xr_talk", "xr_taskbar", "xr_talk_taskbar", "xr_nav_taskbar", "xr_terminal", "xr_wall_lids", "xr_window_follow", "xr_wrist_stats",
        "xr_ui_over", "xr_ui_steady", "xr_fps", "xr_one_window", "xr_menus_actionbar", "xr_pointer_triggers", "xr_gizmo_hands",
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
