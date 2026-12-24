#include "test_canvas.c"
#ifdef zox_tests
#include "canvas_fade.c"
#include "shared_canvas.c"
#ifdef zox_sdl
#include "canvas_resize.c"
#endif

static void zox_tsts_canvas2(void) {
    zox_tst_add("canvas_fade", zox_tst_canvas_fade_ready, zox_tst_canvas_fade_check, 10);   // bare entities
    zox_tst_add("shared_canvas_input", zox_tst_shared_canvas_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_setup("shared_canvas_input", NULL, 1);
    zox_tst_ui_set_app("shared_canvas_input");
#ifdef zox_sdl
    zox_tst_add("canvas_resize_input", zox_tst_canvas_resize_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_args("canvas_resize_input", "--window 640x360");    // its layout needs the room
    zox_tst_set_setup("canvas_resize_input", NULL, 1);
    zox_tst_ui_set_app("canvas_resize_input");
#endif
}
#endif
