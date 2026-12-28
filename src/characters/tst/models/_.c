#include "editor_playtest.c"

void zox_tsts_zoxel_models(ecs* world) {
    (void) world;
    zox_tst_add("editor_playtest", zox_tst_editor_playtest_ready, zox_tst_editor_playtest_check, 240);
    zox_tst_set_game("editor_playtest");
    zox_tst_set_tool("editor_playtest");   // a scripted playtest, its screenshots to look at: in no suite, run by name
}
