// game tests of models: zoxel's generated realm content
#include "model_shapes.c"
#include "graph_view.c"
#include "graph_preview.c"
#include "editor_playtest.c"

void zox_tsts_zoxel_models(ecs* world) {
    (void) world;
    zox_tst_add("model_shapes", zox_tst_model_shapes_ready, zox_tst_model_shapes_check, 60);
    zox_tst_set_setup("model_shapes", NULL, 1);
    zox_tst_set_app("model_shapes");
    zox_tst_add("graph_view", zox_tst_graph_view_ready, NULL, 120);
    zox_tst_set_setup("graph_view", NULL, 1);
    zox_tst_set_app("graph_view");
    zox_tst_set_tool("graph_view");
    zox_tst_add("graph_preview", zox_tst_graph_preview_ready, zox_tst_graph_preview_check, 60);
    zox_tst_set_setup("graph_preview", NULL, 1);
    zox_tst_set_app("graph_preview");
    zox_tst_add("editor_playtest", zox_tst_editor_playtest_ready, zox_tst_editor_playtest_check, 240);
    zox_tst_set_game("editor_playtest");
    zox_tst_set_tool("editor_playtest");   // a scripted playtest, its screenshots to look at: in no suite, run by name
}
