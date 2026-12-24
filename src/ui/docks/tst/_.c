#include "docks.c"
#include "tabs.c"

static void zox_tsts_docks(void) {
#ifndef zox_headless
    zox_tst_add("window_docks", zox_tst_docks_ready, zox_tst_docks_check, 30);
    zox_tst_set_args("window_docks", "--window 640x360");    // its layout needs the room
    zox_tst_set_setup("window_docks", zox_tst_ui_screen_setup_or(NULL), 1);   // its game camera
    zox_tst_ui_set_app("window_docks");
    zox_tst_add("window_tabs", zox_tst_tabs_ready, zox_tst_docks_check, 30);
    zox_tst_set_setup("window_tabs", zox_tst_ui_screen_setup_or(NULL), 1);
    zox_tst_ui_set_app("window_tabs");
#endif
}
