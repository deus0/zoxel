#include "label.c"
#include "tooltip.c"
#include "filter.c"

void zox_systems_quests_ui(ecs* world) {
    zox_system_1(quest_log_filter_system, zoxp_spawn, [none] QuestsDirty);
    /*zox_system(
        quest_icon_tooltip_system,
        zoxp_update,
        [in] interactions.SelectState,
        [none] elements2.Icon
    );
    zox_system(
        quest_icon_label_system,
        zoxp_update,
        [out] texts.TextData,
        [none] elements2.Label
    );*/
}
