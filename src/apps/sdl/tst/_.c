#include "fixture.c"
#include "opengl.c"
#include "mouse_focus.c"
#include "touch.c"
#ifdef zox_sdl3
    #include "alt_tab.c"
    #include "core.c"
    #include "window_mode.c"
    #include "hdr.c"
#endif
#include "vulkan_surface.c"

void zox_tsts_sdl() {
    zox_tst_add("sdl_mouse_focus", zox_tst_sdl_mouse_focus_ready, zox_tst_sdl_mouse_focus_check, 30);
    zox_tst_set_setup("sdl_mouse_focus", NULL, 1);
    zox_tst_add("sdl_touch", zox_tst_sdl_touch_ready, zox_tst_sdl_touch_check, 30);
    zox_tst_set_setup("sdl_touch", zox_tst_sdl_touch_setup_or(NULL), 1);
#ifdef zox_sdl3
    zox_tst_add("sdl_alt_tab", zox_tst_sdl_alt_tab_ready, zox_tst_sdl_alt_tab_check, 60);
    zox_tst_set_setup("sdl_alt_tab", zox_tst_app_setup_or(NULL), 1);
    zox_tst_add("sdl_window", zox_tst_sdl_window_ready, zox_tst_sdl_window_check, 30);
    zox_tst_set_setup("sdl_window", zox_tst_app_setup_or(NULL), 1);
    zox_tst_add("sdl_resize", zox_tst_sdl_resize_ready, zox_tst_sdl_resize_check, 60);
    zox_tst_set_setup("sdl_resize", zox_tst_app_setup_or(NULL), 1);
    zox_tsts_sdl_hdr();
    zox_tst_add("sdl_window_mode", zox_tst_sdl_window_mode_ready, zox_tst_sdl_window_mode_check, 60);
    zox_tst_set_setup("sdl_window_mode", zox_tst_app_setup_or(NULL), 1);
    zox_tst_add("sdl_window_restore", zox_tst_sdl_window_mode_ready, zox_tst_sdl_window_mode_check, 60);
    zox_tst_set_setup("sdl_window_restore", zox_tst_sdl_window_restore_setup, 1);
    zox_tst_add("sdl_quit", zox_tst_sdl_quit_ready, zox_tst_sdl_quit_check, 60);
    zox_tst_set_exits("sdl_quit");
#ifdef zox_module_universe
    zox_tst_set_setup("sdl_quit", zox_tst_app_setup, 0);
#endif
#endif
#ifdef zox_vulkan
    zox_tst_add("sdl_vulkan_surface", zox_tst_sdl_vulkan_surface_ready, zox_tst_sdl_vulkan_surface_check, 60);
#endif
    static const char* app_tests[] = {
        "sdl_alt_tab", "sdl_hdr_events", "sdl_mouse_focus", "sdl_quit", "sdl_resize", "sdl_touch", "sdl_window", "sdl_window_mode",
        "sdl_window_restore",
    };
    for (uint i = 0; i < sizeof(app_tests) / sizeof(*app_tests); i++) {
        zox_tst_set_app(app_tests[i]);
    }
}
