#include "action.c"
#include "has.c"
#include "slay.c"
#include "collect.c"
#include "marker.c"

// a quest's progress changed in place (its DataDirty): its journal hears of it (saves)
void quest_saved_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_modified(it->entities[i], QuestValue);
    }
}

void zox_events_quests(ecs* world) {
    zox_on_add(quest_handin_requested_event, [none] quests.QuestHandinRequested);
    zox_on_add(quest_handin_requested_event, [none] quests.QuestRewardRequested);
    zox_on_add(quest_saved_event, [none] quests.QuestValue, [none] slots.DataDirty);
    // when a node begins (Begin is added each time a process moves to a node, Update only when it wasn't
    //  already there, so a process dirtied again missed its quest nodes: has quest said "You did well...")
    zox_on_add(
        zox_event_give_quest,
        [none] nodes.NodeRun,
        [none] core.Begin,
    );
    zox_on_add(
        zox_event_has_quest,
        [none] nodes.NodeRun,
        [none] core.Begin,
    );
    zox_on_add(
        zox_event_quest_slay,
        [none] characters.Character,
        [none] core.DeathDirty, // Dead,
    );
    zox_on_add(zox_event_quest_collect, [none] items.Item, [none] items.QuantityDirty);
    zox_on_add(zox_event_quest_collect_given, [none] quests.Quest, [none] quests.CollectQuest, [none] quests.QuestDoing);
    zox_on_add(
        zox_event_quest_marker,
        [none] quests.Quest,
        [none] !quests.QuestHandedin,
        [none] core.Dirty,
    );
}
