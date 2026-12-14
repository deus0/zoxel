// collect quests (CollectQuest): hold QuestTarget of the realm quest's item (its ItemLink), counted from the holder's
//  items as their quantities change (QuantityDirty); done while it holds enough, not done below it

// counts a collect quest's item again: its value, done at its target
void quest_collect_update(ecs* world, entity character, entity user_quest) {
    if (!zox_valid(character) || !zox_has(user_quest, CollectQuest) || zox_has(user_quest, QuestHandedin)) {
        return;
    }
    const byte target = zox_getv(user_quest, QuestTarget);
    const uint count = count_user_items(world, character, get_quest_item(world, user_quest));
    const byte value = count < target ? count : target;
    if (value == zox_getv(user_quest, QuestValue)) {
        return;
    }
    zox_setv(user_quest, QuestValue, value);
    // done before Dirty, so the marker update sees it
    if (value == target) {
        zox_add(user_quest, QuestDone);
    } else {
        zox_remove(user_quest, QuestDone);
    }
    zox_add(user_quest, Dirty);
    zox_add(user_quest, DataDirty);
}

// an item's quantity changed (picked up, eaten, taken): its holder's collect quests count again
void zox_event_quest_collect(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity character = zox_get_parent(world, e);
        if (!zox_valid(character)) {
            continue;
        }
        iter it2 = zox_children(world, character);
        while (zox_children_next(it2)) {
            for (int j = 0; j < it2.count; j++) {
                if (zox_has(it2.entities[j], Quest)) {
                    quest_collect_update(world, character, it2.entities[j]);
                }
            }
        }
    }
}

// a collect quest given counts what its taker already holds
void zox_event_quest_collect_given(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        quest_collect_update(world, zox_get_parent(world, e), e);
    }
}
