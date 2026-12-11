// game tests of models: zoxel's generated realm content
#include "model_shapes.c"

void zox_tsts_zoxel_models(ecs* world) {
    (void) world;
    zox_tst_add("model_shapes", zox_tst_model_shapes_ready, zox_tst_model_shapes_check, 60);
    zox_tst_set_setup("model_shapes", NULL, 1);
    zox_tst_set_app("model_shapes");
}
