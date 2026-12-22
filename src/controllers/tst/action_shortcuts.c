// Exercise all ten shortcuts through the player's keyboard and actionbar, without streamed terrain.
static byte zox_tst_action_shortcuts_ready(ecs* world) {
    static entity menu;
    if (!zox_tst_void_player_ready(world)) {
        return 0;
    }
    const entity canvas = zox_get_link(world, dbg_player, CanvasLink);
    if (!menu) {
        menu = zox_get_child_by_id(world, canvas, zox_id(MenuActions));
        if (!menu) {
            // Force less space than the ten default-size frames require at this UI scale.
            int2 size = zox_getv(canvas, LayoutSize);
            size.x = (default_frame_size / 4) * ui_scale * 8;
            zox_setm(canvas, LayoutSize, size);
            menu = spawn_menu_actions(world, dbg_player);
        }
        return 0;
    }
    const entity grid = get_window_grid(world, menu);
    return zox_valid(grid) && zox_get_children_count(world, grid) == 10;
}

static void zox_tst_action_shortcuts_check(ecs* world) {
    const entity character = zox_get_link(world, dbg_player, CharacterLink);
    const entity canvas = zox_get_link(world, dbg_player, CanvasLink);
    const entity menu = zox_get_child_by_id(world, canvas, zox_id(MenuActions));
    const entity grid = get_window_grid(world, menu);
    const entity view = zox_get_link(world, menu, ScrollviewLink);
    const entity scrollbar = zox_get_child_by_id(world, view, zox_id(Scrollbar));
    zox_tst_check(zox_getv(grid, GridSize).x == 10 && zox_getv(grid, GridSize).y == 1,
        "the actionbar wrapped on a narrow canvas");
    zox_tst_check(zox_valid(scrollbar) && zox_has(scrollbar, Invisible),
        "the actionbar showed its vertical scrollbar on spawn");
    entity frames[10];
    const uint count = zox_get_children_by_id(world, grid, frames, 10, zox_id(ActionFrame));
    entity keyboard = zox_get_child_by_id(world, dbg_player, zox_id(Keyboard));
    if (!keyboard) {
        keyboard = spawn_keyboard(world, prefab_keyboard);
        zox_set_parent_non_fragment(world, keyboard, dbg_player);
    }
    zox_remove(keyboard, Disabled);     // the device in use
    set_player_action(world, dbg_player, 9);
    for (byte i = 0; i < 10; i++) {
        const byte number = i == 9 ? zox_key_0 : zox_key_1 + i;
        const entity key = keyboard_get_key(world, keyboard, number);
        zox_defer_begin();
        keyboard_set_key(world, key, 1);
        zox_run(world, zox_id(input_actions_system));
        zox_run(world, zox_id(actions_shortcut_system));
        zox_defer_end();
        zox_tst_check(zox_getv(character, ActionIndex) == i, "shortcut [%i] did not select slot [%i]", (i + 1) % 10, i);
        const entity frame = get_child_at_index(world, frames, count, i);
        zox_tst_check(zox_valid(frame) && zox_getv(frame, ActiveState), "slot [%i] did not highlight", i);
        keyboard_set_key(world, key, 0);
    }
}
