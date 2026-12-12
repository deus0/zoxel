#include "lid.c"
#include "loot.c"

void zox_tsts_chests(ecs* world) {
    zox_tst_add("chest_lid", zox_tst_chest_lid_ready, zox_tst_chest_lid_check, 30);
    zox_tst_add("chest_loot", zox_tst_chest_loot_ready, zox_tst_chest_loot_check, 30);
}
