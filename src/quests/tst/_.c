#include "allquests.c"
#ifdef zox_tests
#include "quest.c"
#include "tracker_text.c"
#include "collect.c"
#include "reward_drop.c"
#include "map_marker.c"
#include "quest_log.c"
#include "quest_tooltip.c"

void zox_tsts_quests(ecs* world) {
    zox_tsts_quest(world);
    zox_tsts_quest_collect(world);
    zox_tsts_quest_reward_drop(world);
    zox_tsts_quest_log(world);
    zox_tst_add("quest_tracker_text", zox_tst_quest_tracker_text_ready, zox_tst_quest_tracker_text_check, 30);
    zox_tst_set_setup("quest_tracker_text", NULL, 1);
    zox_tst_add("quest_tooltip_long", zox_tst_quest_tooltip_long_ready, zox_tst_quest_tooltip_long_check, 30);
    zox_tst_set_setup("quest_tooltip_long", NULL, 1);
    zox_tst_add("map_quest_marker", zox_tst_map_quest_marker_ready, zox_tst_map_quest_marker_check, 10);
    zox_tst_set_setup("map_quest_marker", NULL, 1);
}
#endif
