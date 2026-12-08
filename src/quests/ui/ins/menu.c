entity spawn_player_menu_quests(
    ecs* world,
    entity player)
{
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const entity character = zox_get_link(world, player, CharacterLink);
    entity todo[layouts2_children_capacity], done[layouts2_children_capacity];
    uint todo_count, done_count;
    quest_log_filters(world, character, todo, done, &todo_count, &done_count);
    const char* names[] = { "ToDo", "Done" };
    const entity window = spawn_datagrid_tabs(world, prefab_window, prefab_frame, prefab_icon, prefab_label2,
        3 * ui_scale, canvas, character, "Quests", names, todo, todo_count, done, done_count, zox_id(QuestIcon), 0);
    zox_add(window, MenuQuests);
    return window;
}
