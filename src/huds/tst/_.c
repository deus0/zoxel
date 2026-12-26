#include "fixture.c"
#include "load.c"
#include "menus.c"
#include "start_label.c"
#include "end_game.c"
#include "load_bar.c"
#include "mouse.c"
#include "mouse_leave.c"
#include "tooltips.c"
#include "tooltip_blink.c"
#include "options.c"
#include "options_tabs.c"
#include "options_disabled.c"
#include "options_resize.c"
#include "scroll.c"
#include "exit.c"
#include "list.c"
#include "layout.c"
#include "ui_scale_slider.c"
#include "pause_settings.c"
#include "font.c"
#include "crosshair.c"
#include "realm_info.c"
#include "realm_forget.c"
#include "datagrid_empty.c"

#include "navigator.c"
#include "taskbar.c"
#include "taskbar_icons.c"
#include "split_join.c"
#include "split_screen.c"
#include "coop_fixture.c"
#include "realm_name.c"

#include "terminal.c"
#include "terminal_wheel.c"
#include "window_fit3.c"

void zox_tsts_huds(ecs* world) {
    zox_tsts_load_bar(world);
    zox_tst_add("terminal_args", zox_tst_terminal_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_huds_set_app("terminal_args");
    zox_tst_add("terminal_wheel", zox_tst_terminal_wheel_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_huds_set_app("terminal_wheel");
    zox_tst_add("terminal_resize", zox_tst_terminal_resize_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_huds_set_app("terminal_resize");
    zox_tst_add("taskbar_lifecycle", zox_tst_taskbar_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_args("taskbar_lifecycle", "--window 640x360");    // its layout needs the room
    zox_tst_huds_set_app("taskbar_lifecycle");
    zox_tst_add("taskbar_icons", zox_tst_taskbar_icons_ready, zox_tst_taskbar_icons_check, 20);
    zox_tst_huds_set_app("taskbar_icons");
    zox_tsts_huds_load();
    zox_tst_add("start_label", zox_tst_start_label_ready, zox_tst_start_label_check, 30);
    zox_tst_huds_set_app("start_label");
    zox_tst_add("menu_flow", zox_tst_menu_flow_ready, zox_tst_menu_flow_check, 120);
    zox_tst_set_game("menu_flow");
    zox_tst_add("end_game_cleanup", zox_tst_end_game_ready, zox_tst_end_game_check, 180);
    // the whole game, a minute or two: manual, its joining and split are tst split_join
    zox_tst_set_game("end_game_cleanup");
    zox_tst_set_manual("end_game_cleanup");     // two minutes (bsh/tests/game_flows.sh)
    zox_tst_set_setup("end_game_cleanup", zox_tst_end_game_setup, 1);
    // leaving crashed on vulkan alone, a program destroyed mid frame: run it there too
    zox_tst_set_args("end_game_cleanup", "--far 2 --window 320x180");  // counts, not looks: less land to stream and free
    zox_tst_set_setup("menu_flow", zox_tst_level_setup, 1);
    zox_tst_add("realm_name_input", zox_tst_realm_name_input_ready, zox_tst_realm_name_input_check, 60);
    zox_tst_set_args("realm_name_input", "--window 640x360");    // its layout needs the room
    zox_tst_huds_set_app("realm_name_input");
#ifndef zox_module_universe
    // a game's level, two players: the full app's
    zox_tst_add("split_screen", zox_tst_split_screen_ready, zox_tst_split_screen_check, 180);
    zox_tst_set_setup("split_screen", zox_tst_level_setup, 1);
    zox_tst_set_full("split_screen");
    zox_tst_set_manual("split_screen");
    zox_tst_add("split_screen_game", zox_tst_split_screen_ready, zox_tst_split_screen_check, 180);
    // the whole game, a minute or two: manual, its joining and split are tst split_join
    zox_tst_set_game("split_screen_game");
    zox_tst_set_manual("split_screen_game");
    zox_tst_set_setup("split_screen_game", zox_tst_split_screen_game_setup, 1);
#endif
    zox_tst_add("split_join", zox_tst_split_join_ready, zox_tst_split_join_check, 30);
    zox_tst_huds_set_app("split_join");
    zox_tsts_window_fit3();
    zox_tst_add("mouse_click", zox_tst_mouse_click_ready, zox_tst_mouse_click_check, 60);
    zox_tst_huds_set_app("mouse_click");
    zox_tst_add("mouse_leave", zox_tst_mouse_leave_ready, zox_tst_mouse_leave_check, 60);
    zox_tst_huds_set_app("mouse_leave");
    zox_tst_add("ui_leaks", zox_tst_ui_leaks_ready, zox_tst_ui_leaks_check, 120);
    zox_tst_huds_set_app("ui_leaks");
    zox_tst_add("tooltips", zox_tst_tooltips_ready, zox_tst_tooltips_check, 120);   // 40 rounds: ~100s on a busy llvmpipe
    zox_tst_huds_set_app("tooltips");
    zox_tst_add("tooltip_blink", zox_tst_tooltip_blink_ready, zox_tst_tooltip_blink_check, 60);
    zox_tst_huds_set_app("tooltip_blink");
    zox_tst_add("options_toggle", zox_tst_options_toggle_ready, zox_tst_options_toggle_check, 60);
    zox_tst_huds_set_app("options_toggle");
    zox_tst_add("scroll_wheel", zox_tst_scroll_wheel_ready, zox_tst_scroll_wheel_check, 60);
    zox_tst_huds_set_app("scroll_wheel");
    zox_tst_add("exit_menu", zox_tst_exit_menu_ready, zox_tst_exit_check, 60);
    zox_tst_set_exits("exit_menu");
    zox_tst_huds_set_app("exit_menu");
#ifndef zox_module_universe
    // a game played (streaming, npcs): the full app's
    zox_tst_add("exit_game", zox_tst_exit_game_ready, zox_tst_exit_check, 90);
    zox_tst_set_exits("exit_game");
    zox_tst_set_full("exit_game");
    zox_tst_set_manual("exit_game");
#endif
    zox_tst_add("list_order", zox_tst_list_order_ready, zox_tst_list_order_check, 60);
    zox_tst_huds_set_app("list_order");
    zox_tst_add("options_tabs", zox_tst_options_tabs_ready, zox_tst_options_tabs_check, 60);
    zox_tst_huds_set_app("options_tabs");
#ifndef zox_headless
    zox_tst_add("options_resize", zox_tst_options_resize_ready, zox_tst_options_resize_check, 60);
    zox_tst_huds_set_app("options_resize");
#endif
    zox_tst_add("ui_layout", zox_tst_ui_layout_ready, zox_tst_ui_layout_check, 90);
    zox_tst_set_args("ui_layout", "--window 640x360");    // its layout needs the room
    zox_tst_huds_set_app("ui_layout");
    zox_tst_add("ui_scale_slider", zox_tst_ui_scale_slider_ready, zox_tst_ui_scale_slider_check, 60);
    zox_tst_huds_set_app("ui_scale_slider");
    zox_tst_add("pause_settings", zox_tst_pause_settings_ready, zox_tst_pause_settings_check, 30);
    zox_tst_huds_set_app("pause_settings");
    zox_tst_add("options_disabled", zox_tst_options_disabled_ready, zox_tst_options_disabled_check, 60);
    zox_tst_huds_set_app("options_disabled");
    zox_tst_add("font_glyphs", zox_tst_font_glyphs_ready, zox_tst_font_glyphs_check, 60);
    zox_tst_huds_set_app("font_glyphs");
    zox_tst_add("crosshair_scale", zox_tst_crosshair_ready, zox_tst_crosshair_check, 30);    // headless: its tweens run by hand
    zox_tst_add("realm_info", zox_tst_realm_info_ready, zox_tst_realm_info_check, 60);
    zox_tst_huds_set_app("realm_info");
    zox_tst_add("realm_forget", zox_tst_realm_forget_ready, zox_tst_realm_forget_check, 60);
    zox_tst_huds_set_app("realm_forget");
    zox_tst_add("datagrid_empty", zox_tst_datagrid_empty_ready, zox_tst_datagrid_empty_check, 30);
    zox_tst_huds_set_app("datagrid_empty");
    zox_tsts_navigator(world);
}
