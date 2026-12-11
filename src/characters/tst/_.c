#include "character.c"
#include "footsteps.c"
#include "swim.c"
#include "doorway.c"
#include "character_light.c"
#include "step_gap.c"
#include "save_home.c"
#include "model_seed.c"

void zox_tsts_characters(ecs* world) {
    zox_tsts_footsteps(world);
    zox_tsts_swim(world);
    zox_tsts_doorway(world);
    zox_tsts_character_light(world);
    zox_tsts_step_gap(world);
    zox_tst_add("character_home_save", zox_tst_character_home_save_ready, zox_tst_character_home_save_check, 30);
    zox_tst_set_setup("character_home_save", NULL, 1);
    zox_tst_add("character_model_seed", zox_tst_character_model_seed_ready, zox_tst_character_model_seed_check, 30);
    zox_tst_set_setup("character_model_seed", NULL, 1);
}
