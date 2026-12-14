// game tests of quests: they play the game (the player, controllers/tst)
#include "quest_log_tracked.c"
#include "quest_log_new.c"

void zox_tsts_zoxel_quests(ecs* world) {
    zox_tsts_quest_log_tracked(world);
    zox_tst_set_app("quest_log_tracked");
    zox_tsts_quest_log_new(world);
    zox_tst_set_app("quest_log_new");
}
