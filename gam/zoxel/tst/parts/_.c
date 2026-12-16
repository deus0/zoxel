// game tests of parts: they play the game (the player, controllers/tst)
#include "clothes_skin.c"
#include "clothes.c"
#include "chicken_head.c"

void zox_tsts_zoxel_parts(ecs* world) {
    zox_tsts_clothes(world);
    zox_tst_add("chicken_head_views", zox_tst_chicken_head_views_ready, zox_tst_model_views_check, 60);
    zox_tst_set_setup("chicken_head_views", zox_tst_views_setup, 1);
    zox_tst_set_app("chicken_head_views");
}
