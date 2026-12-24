// Quests asked to be rewarded (QuestRewardRequested) and handed in (QuestHandinRequested), in the writable phase: a
//  quest's item and its coins each see the slot the one before took. Off till one is asked (quest_handin_requested_event),
//  so an idle frame has no merge for it
//  - rewards first: one asked with its hand in waits a frame, its emptied stacks gone by then (quantity_zero_system) and
//    their slots free
void quest_handin_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    zox_disable(it->system);
    entity_array_d* rewards = zox_each_collect(world, zox_id(QuestRewardRequested));
    for (size_t i = 0; i < rewards->size; i++) {
        const entity quest = rewards->data[i];
        if (!zox_has(quest, QuestHandedin) && zox_has(quest, QuestHandinRequested)) {
            zox_enable(it->system);
            continue;
        }
        reward_quest(world, quest);
        zox_remove(quest, QuestRewardRequested);
    }
    dispose_entity_array_d(rewards);
    entity_array_d* handins = zox_each_collect(world, zox_id(QuestHandinRequested));
    for (size_t i = 0; i < handins->size; i++) {
        const entity quest = handins->data[i];
        hand_in_quest(world, quest);
        zox_remove(quest, QuestHandinRequested);
    }
    dispose_entity_array_d(handins);
    zox_sys_on_end();
} zoxd_system(quest_handin_system);

static void quest_handin_requested_event(iter* it) {
    zox_sys_world();
    zox_enable(zox_id(quest_handin_system));
}
