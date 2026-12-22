#include "transforms.c"
#ifdef zox_tests
#include "window_contents.c"

void zox_tsts_ui(ecs* world) {
    // a window's contents as it's resized: windows' layout, a render frame (render textures) in it
    zox_tst_add("window_contents_resize", zox_tst_window_contents_ready, zox_tst_window_contents_check, 20);
    zox_tst_set_setup("window_contents_resize", NULL, 1);
    zox_tst_ui_set_app("window_contents_resize");
}
#endif
