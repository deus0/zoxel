#include "deferred_spawn.c"
#include "hidden_row.c"
#include "cube_lines.c"
#include "layers.c"

static void zox_tsts_elements3(void) {
    zox_tst_add("ui3_deferred_spawn", zox_tst_ui3_deferred_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_setup("ui3_deferred_spawn", NULL, 1);
    zox_tst_add("ui3_hidden_row_relabel", zox_tst_ui3_hidden_row_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_setup("ui3_hidden_row_relabel", NULL, 1);
    zox_tst_add("ui3_cube_lines", zox_tst_ucl_ready, zox_tst_ucl_check, 30);
    zox_tst_set_setup("ui3_cube_lines", zox_tst_ucl_setup, 1);
    zox_tst_add("ui3_layers", zox_tst_ul_ready, zox_tst_ul_check, 30);
    zox_tst_set_setup("ui3_layers", zox_tst_ul_setup, 1);
    zox_tst_ui_set_app("ui3_layers");
}
