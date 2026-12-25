#include "chance.c"
#include "catch.c"
#include "rules.c"

void zox_tsts_pals(ecs* world) {
    (void) world;
    zox_tst_add("capture_chance", zox_tst_capture_chance_ready, zox_tst_capture_chance_check, 10);
    zox_tst_add("zoxball_catch", zox_tst_zoxball_catch_ready, zox_tst_zoxball_catch_check, 10);
    zox_tst_add("pal_rules", zox_tst_pal_rules_ready, zox_tst_pal_rules_check, 10);
}
