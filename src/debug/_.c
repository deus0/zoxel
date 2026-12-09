
// TODO: Remove this module, just use module dbg folders
#include "fun/_.c"
#include "ins/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "ins/visual_tests_tst.c"
#include "ins/gizmos_tst.c"
#include "ins/split_huds_tst.c"
#include "ins/map_markers_tst.c"
#endif

void dispose_debug(ecs* world, void* ctx) {
    dispose_amd();
}

static void process_launch_debug(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "debug"), argv) &&
            !strcmp(argv[1], "--camera-gizmos")) {
            zox_camera_gizmos = 1;
        }
    }
}

void import_debug(ecs* world) {
    zox_module(debug);
    spawn_launch_arg(world, zox_lookup(world, "debug"), "--camera-gizmos");
    zox_on_add(process_launch_debug, [none] args.ArgInvoke);
#ifdef zox_debug
    zox_on_add(sound_debug_event, [in] sounds.SoundData, [none] sounds.Sound, [none] core.Dirty);
#endif
    zox_system_1(
        ray_debug_system,
        zoxp_spawn,
        [in] raycasts.RaycastOrigin,
        [in] raycasts.RaycastNormal
    );
    zoxd_systems_light3_debug(world);
    zox_systems_tunks_debug(world);
    initialize_amd();
    zox_module_dispose(dispose_debug);
    register_visual_tests(world);
    register_gizmos_settings(world);
    register_debug_commands(world);
#ifdef zox_tests
#ifndef zox_module_universe
    zox_tst_add("visual_tests", zox_tst_visual_tests_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_setup("visual_tests", NULL, 1);
    zox_tst_add("gizmo_settings", zox_tst_gizmo_settings_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_setup("gizmo_settings", NULL, 1);
    zox_tst_add("coop_map_markers", zox_tst_coop_map_markers_ready, zox_tst_coop_map_markers_check, 120);
    zox_tst_set_setup("coop_map_markers", zox_tst_split_screen_huds_setup, 0);
    zox_tst_add("coop_map_markers_flight", zox_tst_coop_map_markers_ready, zox_tst_coop_map_markers_flight_check, 120);
    zox_tst_set_setup("coop_map_markers_flight", zox_tst_coop_map_markers_flight_setup, 0);
    zox_tst_set_game("coop_map_markers_flight");
    zox_tst_add("split_screen_huds", zox_tst_split_screen_huds_ready, zox_tst_split_screen_huds_check, 120);
    zox_tst_set_setup("split_screen_huds", zox_tst_split_screen_huds_setup, 0);
    zox_tst_set_game("split_screen_huds");
    zox_tst_set_app("visual_tests");
    zox_tst_set_app("gizmo_settings");
    zox_tst_set_app("coop_map_markers");
#endif
#endif
}
