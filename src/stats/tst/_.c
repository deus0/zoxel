#include "regen.c"
#include "experience.c"
#include "healthbar.c"
#include "levels_raise.c"

static byte zox_tst_stat_state_ready(ecs* world) {
    const entity stat = zox_new();
    zox_setv(stat, StatValue, 5.5f);
    zox_setv(stat, StatValueMax, 10);
    zox_tst_check(!change_stat_state(world, stat, -0.25f) && zox_getv(stat, StatValue) == 5.25f,
        "a fractional change altered the whole value or was lost");
    zox_tst_check(change_stat_state(world, stat, -20) && zox_getv(stat, StatValue) == 0,
        "damage did not clamp at zero");
    zox_tst_check(change_stat_state(world, stat, 20) && zox_getv(stat, StatValue) == 10,
        "healing did not clamp at the resource maximum");
    return 1;
}

void zox_tsts_stats(ecs* world) {
    zox_tst_add("stat_state", zox_tst_stat_state_ready, NULL, 10);
    zox_tst_set_setup("stat_state", NULL, 1);
    zox_tst_add("healthbar_style", zox_tst_healthbar_ready, zox_tst_healthbar_check, 10);
    zox_tst_set_setup("healthbar_style", NULL, 1);
    zox_tst_add("levels_raise", zox_tst_levels_raise_ready, NULL, 10);
    zox_tst_set_setup("levels_raise", NULL, 1);
    zox_tst_add("sleep_regen", zox_tst_sleep_regen_ready, zox_tst_sleep_regen_check, 30);
    zox_tst_set_setup("sleep_regen", zox_tst_world_setup, 1);
    zox_tst_add("kill_experience", zox_tst_kill_experience_ready, zox_tst_kill_experience_check, 30);
    zox_tst_set_setup("kill_experience", zox_tst_world_setup, 1);
}
