/*
 * +------------------------------------------------------+
 * | Zox Module: UI                                       |
 * |                                                      |
 * |  Panels - Labels - Buttons - Layouts - Interface     |
 * |                                                      |
 * |  Uses: Transforms2 - Layout2 - Interaction           |
 * |                                                      |
 * +------------------------------------------------------+
 **/
byte is_log_dragging = 0;
#if defined(zox_tests) && defined(zox_module_universe) && defined(zox_sdl)
// a test's setup in a module build (a full app boots its own): the ui fixture (tst/fixtures.c), or with its game
//  camera's screen; named by tests registered before it's included
void zox_tst_ui_fixture_setup(void);
void zox_tst_ui_screen_setup(void);
#define zox_tst_ui_setup_or(fun) zox_tst_ui_fixture_setup
#define zox_tst_ui_screen_setup_or(fun) zox_tst_ui_screen_setup
#else
#define zox_tst_ui_setup_or(fun) fun
#define zox_tst_ui_screen_setup_or(fun) fun
#endif
#include "set/_.c"
#include "com/_.c"
#include "dat/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "canvas2/_.c"
#include "masks/_.c"
#include "interaction/_.c"
#include "glyphs/_.c"
#include "texts/_.c"
#include "tst/helpers.c"
#include "tooltips/_.c"
#include "eve/style.c"
#ifdef zox_tests
#include "tst/fixtures.c"
#endif
#include "canvas3/_.c"
#include "widgets/_.c"
#ifdef zox_tests
#include "masks/tst/_.c"
#endif
#include "docks/_.c"
#include "windows/_.c"
#ifdef zox_tests
#include "docks/tst/_.c"
#endif
#include "navigation/_.c"
#include "touch/_.c"
#include "render_textures/_.c"
#include "containers/_.c"
#include "dbg/_.c"
#include "canvas2/tst/_.c"
#include "tst/_.c"

static void ui_scale_boot_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        initialize_settings_elements(world);
    }
}

static void process_launch_ui(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "ui"), argv)) {
            arguments_ui(world, argv, 3);
        }
    }
}

void import_ui(ecs* world) {
    zox_module(ui);
    zox_launch_help("Window",
        "    -tu --tinyui            ui scale 1\n"
        "    -su --smallui           ui scale 2\n");
    zox_components_elements(world);
    zox_components_ui_style(world);
    zox_systems_elements(world);
    static const char* launch_args[] = { "-tu", "--tinyui", "-su", "--smallui" };
    spawn_launch_args(world, zox_lookup(world, "ui"), launch_args, 4);
    zox_on_add(process_launch_ui, [none] args.ArgInvoke);
    ui_style = spawn_ui_style(world);
    spawn_element_style(world, zox_id(Element), (color) { 60, 60, 64, 144 }, (color) { 120, 120, 128, 200 });
    spawn_prefabs_elements(world);
    zox_on_add(ui_scale_boot_event, [none] core.Booted);
    zox_on_add(ui_style_dirty_event, [none] ui.UiStyle, [none] core.Dirty);
    zox_add_module(canvas2);
    zox_add_module(glyphs);
    zox_add_module(texts);
    zox_add_module(masks);
    zox_add_module(interactions);
    zox_add_module(tooltips);
    zox_add_module(widgets);
    zox_add_module(canvas3);   // after widgets: its mesh system follows the ones that size them
    zox_add_module(docks);
    zox_add_module(windows);
    zox_add_module(navigation);
    zox_add_module(touch);
    zox_add_module(render_textures);
    zox_add_module(ui_containers);
#ifdef zox_tests
    zox_tsts_ui_containers();
    zox_tsts_docks();
    zox_tsts_masks();
    zox_tsts_canvas2();
    zox_tsts_ui(world);
    static const char* app_tests[] = {
        "font_glyphs_fill", "text_order", "ui_scale", "tooltip_gone", "tooltip_back_to_back", "texture_update",
        "texture_update_stress", "list_layout", "virtual_list", "slider_drag", "scroll_mask", "scroll_track", "fold_arrow",
        "dropdown", "menubar", "menu", "context_menu", "input_field_boundaries", "input_focus_lifecycle", "input_field", "ui3_cube_lines", "ui_bars",
        "window_search", "window_toggle", "window_restyle", "header_touch", "window_resize", "window_resize_frames", "window_grid_resize", "window_resize_layout", "window_title_fit",
        "toggle_group",
        "window_stack_input", "scrollview_overlap", "scroll_corner", "window_past_edge", "navigation_begin", "eyelids",
        "hdr_output_screen", "camera_viewport_spawn",
    };
    for (uint i = 0; i < sizeof(app_tests) / sizeof(*app_tests); i++) {
        zox_tst_ui_set_app(app_tests[i]);
    }
#endif
}
