#include "transforms.c"
#ifdef zox_tests
#include "window_contents.c"
#include "scale_window.c"

void zox_tsts_ui(ecs* world) {
    // a window's contents as it's resized: windows' layout, a render frame (render textures) in it
    zox_tst_add("window_contents_resize", zox_tst_window_contents_ready, zox_tst_window_contents_check, 20);
    zox_tst_set_setup("window_contents_resize", NULL, 1);
    zox_tst_ui_set_app("window_contents_resize");
    zox_tst_add("ui_scale_window", zox_tst_ui_scale_window_ready, zox_tst_ui_scale_window_check, 20);
    zox_tst_set_setup("ui_scale_window", NULL, 1);
    zox_tst_ui_set_app("ui_scale_window");
}
#endif
