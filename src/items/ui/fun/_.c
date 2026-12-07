// Checks if can place icon in skill frame
// NOTE: Returns 1 if can place, 0 if cannot
byte can_place_icon_in_item_frame(ecs* world, entity frame, entity data) {
    if (!zox_valid(frame)) {
        return 0;
    } else if (!zox_has(frame, ItemFrame)) {
        return 1;
    } else if (!zox_valid(data)) {
        return 1;
    } else if (zox_valid(data)) {
        return zox_has(data, Item);
    } else {
        return 1;
    }
}

void data_ui_item_event(ecs* world, ClickEventData event) {
    const entity mouse = get_player_data_mouse(world, event.clicker);
    if (!zox_valid(mouse)) {
        return;
    }
    const entity mouse_data = zox_get_link(world, mouse, DataLink);
    if (!can_place_icon_in_item_frame(world, zox_get_parent(world, event.clicked), mouse_data)) {
        return;
    }
    data_ui_click_transfer(world, mouse, event.clicked);
}
