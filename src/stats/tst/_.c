#include "regen.c"
#include "experience.c"

void zox_tsts_stats(ecs* world) {
    zox_tst_add("sleep_regen", zox_tst_sleep_regen_ready, zox_tst_sleep_regen_check, 30);
    zox_tst_set_setup("sleep_regen", zox_tst_world_setup, 1);
    zox_tst_add("kill_experience", zox_tst_kill_experience_ready, zox_tst_kill_experience_check, 30);
    zox_tst_set_setup("kill_experience", zox_tst_world_setup, 1);
}
