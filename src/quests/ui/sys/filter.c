void quest_log_filter_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity character = zox_get_parent(world, e);
        const entity player = zox_valid(character) ? zox_get_link(world, character, PlayerLink) : 0;
        const entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
        const entity window = zox_valid(canvas) ? zox_get_child_by_id(world, canvas, zox_id(MenuQuests)) : 0;
        if (zox_valid(window)) {
            zox_add(window, QuestsDirty);
        }
    }
}

void quest_log_filter_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_remove(e, QuestsDirty);
        const entity canvas = zox_get_parent(world, e);
        const entity player = zox_valid(canvas) ? zox_get_link(world, canvas, PlayerLink) : 0;
        const entity character = zox_valid(player) ? zox_get_link(world, player, CharacterLink) : 0;
        if (!zox_valid(character)) {
            continue;
        }
        entity todo[layouts2_children_capacity], done[layouts2_children_capacity];
        uint counts[2];
        quest_log_filters(world, character, todo, done, &counts[0], &counts[1]);
        const entity* filtered[2] = { todo, done };
        for (byte t = 0; t < 2; t++) {
            const entity tab = get_window_tab(world, e, t);
            const entity view = zox_valid(tab) ? zox_getv(tab, Target) : 0;
            const entity grid = zox_valid(view) ? zox_get_link(world, view, ListUILink) : 0;
            if (!zox_valid(grid)) {
                continue;
            }
            iter children = zox_children(world, grid);
            while (zox_children_next(children)) {
                for (int j = 0; j < children.count; j++) {
                    zox_delete(children.entities[j]);
                }
            }
            byte2 cells;
            datagrid_measure(counts[t], 3 * ui_scale, &cells);
            spawn_datagrid_cells(world, grid, character, filtered[t], counts[t], prefab_frame, prefab_icon,
                prefab_label2, 3 * ui_scale, cells, zox_id(QuestIcon));
        }
    }
    zox_sys_on_end();
} zoxd_system(quest_log_filter_system);
