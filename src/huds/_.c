/*
 * +----------------------------------------------------------+
 * | Zox Module: HUDS                                         |
 * |                                                          |
 * |  Main Menu - Options - Save Games - Taskbars             |
 * |                                                          |
 * +----------------------------------------------------------+
 */
const byte huds_max_list_elements = 128;
const byte zox_huds_header_font_size = 22;
const byte zox_huds_element_font_size = 10;
const byte zox_huds_list_padding = 8;
const byte zox_huds_window_alignment = zox_alignment_centre;
const float2 zox_huds_window_anchor = (float2) { 0.5f, 0.7f };
byte zox_disable_screen_fader = 0;

#include "set/_.c"
#include "dat/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "eve/_.c"
#include "sys/_.c"
#include "dbg/_.c"
#ifdef zox_tests
    #include "tst/_.c"
#endif
#ifndef zox_disable_net
    #include "net/_.c"
#endif

static void process_launch_huds(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "huds"), argv)) {
            process_arguments_huds(world, argv, 3);
        }
    }
}

// --continue (its own arg): the newest save continued at boot, a new realm if none (huds/eve/new_game.c)
static entity huds_continue_arg = 0;

static void process_launch_continue(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        if (huds_continue_arg && zox_get_link(world, it->entities[i], ArgLink) == huds_continue_arg) {
            zox_autostart_continue = 1;
        }
    }
}

void import_huds(ecs* world) {
    zox_module(huds);
    ui_window3_pose = huds3_window_pose;
    // zox_module_dispose(dispose_gameui);
    // initialize_TaskbarData();
    zox_components_game_ui(world);
    take_input_device(world, zox_id(MapTerminal), zox_id(Keyboard), 20);
    zox_systems_game_ui(world);
    spawn_prefabs_game_ui(world);
    zox_events_huds(world);
    zox_on_add(game_ui_shaders_ready_event, [none] rendering.ShadersReady);
    spawn_launch_arg(world, zox_lookup(world, "huds"), "--autostart");
    zox_on_add(process_launch_huds, [none] args.ArgInvoke);
    huds_continue_arg = spawn_launch_arg(world, zox_lookup(world, "huds"), "--continue");
    zox_on_add(process_launch_continue, [none] args.ArgInvoke);
    spawn_taskbar_manager(world);
    add_taskbar_button(world, (TaskbarData) {
        .index = 10,
        .spawn = &zox_tst_render_texture_character,
        .component_id = zox_id(MenuMirror),
        .texture_name = "taskbar_mirror",
        .tooltip_text = "Mirror"
    });
#ifdef zox_tests
    zox_tsts_huds(world);
#endif
#ifndef zox_disable_net
    zox_add_module(hudsnet);
#endif
}
