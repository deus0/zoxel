#include "stack.c"
#include "search.c"
#include "scroll_overlap.c"
#include "scroll_corner.c"
#include "resize.c"
#include "resize_frames.c"
#include "header_touch.c"
#include "grid.c"
#include "resize_layout.c"
#include "title.c"
#include "past_edge.c"
#include "toggle.c"
#include "restyle.c"
#include "fit3.c"
#include "rows_fit3.c"
#include "twins3.c"
#include "clip3.c"
#include "tooltip_fit3.c"
#include "respawn.c"
#include "toggle_group.c"

static void zox_tsts_windows(void) {
    zox_tst_add("header_touch", zox_tst_header_touch_ready, zox_tst_ui_fixture_check, 20);
    zox_tst_set_setup("header_touch", NULL, 1);
    zox_tst_add("window_search", zox_tst_window_search_ready, zox_tst_ui_fixture_check, 20);
    zox_tst_set_setup("window_search", NULL, 1);
    zox_tst_add("window_resize", zox_tst_window_resize_ready, zox_tst_ui_fixture_check, 20);
    zox_tst_set_args("window_resize", "--window 640x360");    // its layout needs the room
    zox_tst_set_setup("window_resize", NULL, 1);
    zox_tst_add("window_resize_frames", zox_tst_window_resize_frames_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_args("window_resize_frames", "--window 640x360");    // its layout needs the room
    zox_tst_set_setup("window_resize_frames", NULL, 1);
    zox_tst_add("window_grid_resize", zox_tst_window_grid_resize_ready, zox_tst_ui_fixture_check, 20);
    zox_tst_set_args("window_grid_resize", "--window 640x360");    // its layout needs the room
    zox_tst_set_setup("window_grid_resize", NULL, 1);
    zox_tst_add("window_resize_layout", zox_tst_window_resize_layout_ready, zox_tst_ui_fixture_check, 60);
    zox_tst_set_args("window_resize_layout", "--window 640x360");    // its layout needs the room
    zox_tst_set_setup("window_resize_layout", NULL, 1);
    zox_tst_add("window_title_fit", zox_tst_window_title_fit_ready, zox_tst_ui_fixture_check, 20);
    zox_tst_set_setup("window_title_fit", NULL, 1);
    zox_tst_add("window_stack_input", zox_tst_window_stack_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_setup("window_stack_input", NULL, 1);
    zox_tst_add("scrollview_overlap", zox_tst_scroll_overlap_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_setup("scrollview_overlap", NULL, 1);
    zox_tst_add("scroll_corner", zox_tst_scroll_corner_ready, zox_tst_ui_fixture_check, 10);
    zox_tst_set_setup("scroll_corner", NULL, 1);
    zox_tst_add("window_scrollbar_fit", zox_tst_window_scrollbar_fit_ready, zox_tst_window_scrollbar_fit_check, 10);
    zox_tst_add("window_past_edge", zox_tst_window_past_edge_ready, zox_tst_ui_fixture_check, 10);
    zox_tst_set_setup("window_past_edge", NULL, 1);
    zox_tst_add("window_toggle", zox_tst_window_toggle_ready, zox_tst_window_toggle_check, 10);
    zox_tst_set_setup("window_toggle", NULL, 1);
    zox_tst_add("window_respawn", zox_tst_window_respawn_ready, zox_tst_ui_fixture_check, 10);
    zox_tst_set_setup("window_respawn", NULL, 1);
    zox_tst_ui_set_app("window_respawn");
    zox_tst_add("window_restyle", zox_tst_window_restyle_ready, zox_tst_window_restyle_check, 10);
    zox_tst_set_setup("window_restyle", NULL, 1);
    zox_tst_add("window_list_fit3", zox_tst_window_list_fit3_ready, zox_tst_ui_fixture_check, 10);
    zox_tst_set_setup("window_list_fit3", NULL, 1);
    zox_tst_ui_set_app("window_list_fit3");
    zox_tst_add("window_rows_fit3", zox_tst_window_rows_fit3_ready, zox_tst_ui_fixture_check, 10);
    zox_tst_set_setup("window_rows_fit3", NULL, 1);
    zox_tst_ui_set_app("window_rows_fit3");
    zox_tst_add("window3_placed", zox_tst_window3_placed_ready, zox_tst_ui_fixture_check, 10);
    zox_tst_set_setup("window3_placed", NULL, 1);
    zox_tst_ui_set_app("window3_placed");
    zox_tst_add("window_list_clip3", zox_tst_window_list_clip3_ready, zox_tst_ui_fixture_check, 10);
    zox_tst_set_setup("window_list_clip3", NULL, 1);
    zox_tst_ui_set_app("window_list_clip3");
    zox_tst_add("tooltip_fit3", zox_tst_tooltip_fit3_ready, zox_tst_tooltip_fit3_check, 10);
    zox_tst_set_setup("tooltip_fit3", NULL, 1);
    zox_tst_ui_set_app("tooltip_fit3");
    zox_tst_add("toggle_group", zox_tst_toggle_group_ready, zox_tst_ui_fixture_check, 10);
    zox_tst_set_setup("toggle_group", NULL, 1);
    zox_tst_add("ui_style_seeds", zox_tst_ui_style_seeds_ready, zox_tst_ui_style_seeds_check, 10);
}
