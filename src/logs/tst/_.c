#include "log.c"
#include "lines.c"
#include "window.c"

void zox_tsts_game_log(ecs* world) {
    (void) world;
    zox_tst_add("game_log", zox_tst_game_log_ready, NULL, 10);
    zox_tst_set_setup("game_log", NULL, 1);
    zox_tst_add("game_log_lines", zox_tst_game_log_lines_ready, zox_tst_game_log_lines_check, 60);
    zox_tst_huds_set_app("game_log_lines");
    zox_tst_set_args("game_log_lines", "--window 320x240");
    zox_tst_add("game_log_window", zox_tst_game_log_window_ready, zox_tst_ui_fixture_check, 30);
    zox_tst_set_setup("game_log_window", NULL, 1);
    zox_tst_ui_set_app("game_log_window");
    zox_tst_set_args("game_log_window", "--window 480x360");
}
