// a quest node of kind prefab (pre/nodes.c) on quest, name the editor's graph view shows
static entity spawn_node_quest(ecs* world, entity prefab, entity quest, const char* name) {
    zox_instance(prefab);
    zox_name("node_quest");
    set_ZoxName(world, e, name);
    zox_link(world, e, QuestLink, quest);
    return e;
}

entity spawn_node_give_quest(ecs* world, entity quest) {
    return spawn_node_quest(world, prefab_node_give_quest, quest, "give quest");
}

entity spawn_node_handin_quest(ecs* world, entity quest) {
    return spawn_node_quest(world, prefab_node_handin_quest, quest, "hand in quest");
}

entity spawn_node_reward_quest(ecs* world, entity quest) {
    return spawn_node_quest(world, prefab_node_reward_quest, quest, "reward quest");
}

entity spawn_node_has_quest(ecs* world, entity quest) {
    return spawn_node_quest(world, prefab_node_has_quest, quest, "has quest");
}

entity spawn_node_has_quest_done(ecs* world, entity quest) {
    return spawn_node_quest(world, prefab_node_has_quest_done, quest, "quest done");
}

entity spawn_node_has_quest_handedin(ecs* world, entity quest) {
    return spawn_node_quest(world, prefab_node_has_quest_handedin, quest, "handed in");
}
