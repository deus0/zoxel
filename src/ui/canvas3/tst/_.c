#include "cube_lines.c"
#include "layers.c"
#include "layered.c"
#include "overlap.c"
#include "ray_wide.c"
#include "distance_fade.c"
#include "many_elements.c"

static void zox_tsts_canvas3(void) {
    zox_tst_add("ui3_cube_lines", zox_tst_ucl_ready, zox_tst_ucl_check, 30);
    zox_tst_set_setup("ui3_cube_lines", zox_tst_ucl_setup, 1);
    zox_tst_add("ui3_layers", zox_tst_ul_ready, zox_tst_ul_check, 30);
    zox_tst_set_args("ui3_layers", "--window 128x128");
    zox_tst_set_setup("ui3_layers", zox_tst_ul_setup, 1);
    zox_tst_ui_set_app("ui3_layers");
    zox_tst_add("ui3_layered", zox_tst_uly_ready, zox_tst_uly_check, 60);
    zox_tst_set_args("ui3_layered", "--window 640x480");
    zox_tst_set_setup("ui3_layered", zox_tst_ul_setup, 1);
    zox_tst_ui_set_app("ui3_layered");
    zox_tst_set_manual("ui3_layered");
    zox_tst_add("ui3_overlap", zox_tst_uo_ready, zox_tst_uo_check, 30);
    zox_tst_set_args("ui3_overlap", "--window 128x128");
    zox_tst_set_setup("ui3_overlap", zox_tst_ul_setup, 1);
    zox_tst_ui_set_app("ui3_overlap");
    zox_tst_add("ui3_ray_wide", zox_tst_ui3_ray_wide_ready, zox_tst_ui3_ray_wide_check, 5);
    zox_tst_add("ui3_distance_fade", zox_tst_ui3_distance_fade_ready, zox_tst_ui3_distance_fade_check, 5);
    zox_tst_add("ui3_many_elements", zox_tst_ui3_many_elements_ready, zox_tst_ui3_many_elements_check, 5);
}
