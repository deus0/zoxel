// Quests asked to be handed in (QuestHandinRequested), in the writable phase: a quest's item and its coins each see the slot
//  the one before took. Off till one is asked (quest_handin_requested_event), so an idle frame has no merge for it
void quest_handin_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    zox_disable(it->system);
    entity_array_d* requests = zox_each_collect(world, zox_id(QuestHandinRequested));
    for (size_t i = 0; i < requests->size; i++) {
        const entity quest = requests->data[i];
        hand_in_quest(world, quest);
        zox_remove(quest, QuestHandinRequested);
    }
    dispose_entity_array_d(requests);
    zox_sys_on_end();
} zoxd_system(quest_handin_system);

static void quest_handin_requested_event(iter* it) {
    zox_sys_world();
    zox_enable(zox_id(quest_handin_system));
}
