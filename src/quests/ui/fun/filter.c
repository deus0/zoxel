void quest_log_filters(ecs* world, entity character, entity* todo, entity* done, uint* todo_count, uint* done_count) {
    *todo_count = 0;
    *done_count = 0;
    iter quests = zox_children(world, character);
    while (zox_children_next(quests)) {
        for (int i = 0; i < quests.count; i++) {
            const entity quest = quests.entities[i];
            if (!zox_has(quest, Quest)) {
                continue;
            }
            if (zox_has(quest, QuestHandedin)) {
                done[(*done_count)++] = quest;
            } else {
                todo[(*todo_count)++] = quest;
            }
        }
    }
}
