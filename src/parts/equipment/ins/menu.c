void fetch_equip_slots_parts(ecs *world, entity_array_d* entities, entity e) {
    if (zox_has(e, EquipSlot)) {
        entity_array_d_add(entities, e);
    }
    entity slots[zox_children_capacity];
    uint length = zox_get_children_by_id(world, e, slots, zox_children_capacity, zox_id(Slot));
    for (uint k = 0; k < length; k++) {
        entity slot = slots[k];
        fetch_equip_slots_parts(world, entities, slot);
    }
}

void on_frame_updated_equipment(ecs* world, entity body) {
    if (zox_valid(body)) {
       zox_set(body, BodyDirty, { zox_generate_body_start });
    }
}

void data_ui_equipment_event(ecs* world, ClickEventData event) {
    const entity mouse = get_player_data_mouse(world, event.clicker);
    if (!zox_valid(mouse)) {
        return;
    }
    const entity mouse_data = zox_get_link(world, mouse, DataLink);
    if (zox_valid(mouse_data) && !zox_has(mouse_data, EquipItem)) {
        return;
    }
    const entity clicked_data = zox_get_link(world, event.clicked, DataLink);
    const entity any_data = zox_valid(clicked_data) ? clicked_data : mouse_data;
    if (data_ui_click_transfer(world, mouse, event.clicked)) {
        on_frame_updated_equipment(world, zox_get_parent(world, any_data));
    }
}

static entity spawn_player_menu_parts(ecs* world, entity player, byte active) {
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const entity character = zox_get_link(world, player, CharacterLink);
    const entity chest_slot = zox_valid(character) ? zox_get_child_by_id(world, character, zox_id(Body)) : 0;
    if (!zox_valid(canvas) || !zox_valid(chest_slot)) {
        return 0;
    }
    entity_array_d* parts[2] = { create_entity_array_d(1), create_entity_array_d(1) };
    fetch_equip_slots_parts(world, parts[0], chest_slot);
    fetch_slots_body_parts(world, parts[1], chest_slot);
    if (!parts[0]->size || !parts[1]->size) {
        dispose_entity_array_d(parts[0]);
        dispose_entity_array_d(parts[1]);
        return 0;
    }
    const byte label_font_size = 5 * ui_scale;
    const byte2 grid_padding = byte2_single(2 * ui_scale);
    const byte2 grid_margins = byte2_single(4 * ui_scale);
    const int frame_size = (default_frame_size / 4) * ui_scale;
    byte2 cells[2];
    int2 grid_sizes[2];
    int2 content_size = int2_zero;
    for (byte t = 0; t < 2; t++) {
        const byte grid_length = byte_max(4, next_root(parts[t]->size));
        cells[t] = byte2_single(grid_length);
        grid_sizes[t] = calculate_grid_size(cells[t], frame_size, grid_padding, grid_margins);
        content_size.x = int_max(content_size.x, grid_sizes[t].x);
        content_size.y = int_max(content_size.y, grid_sizes[t].y);
    }
    const byte2 button_padding = { 6 * ui_scale, 3 * ui_scale };
    const int margin = 4 * ui_scale;
    const int strip_height = label_font_size + button_padding.y * 2 + margin * 2;
    const int2 window_size = { content_size.x, content_size.y + strip_height };
    const entity3 spawned = spawn_window(world, prefab_window, prefab_body, "Parts", canvas, int2_zero, window_size,
        float2_half, 8 * ui_scale, (byte2) { 10 * ui_scale, 4 * ui_scale }, on_closed_taskbar_window);
    const entity window = spawned.x;
    const entity strip = spawn_uic(world, prefab_element_frame, spawned.z, (float2) { 0.5f, 1 },
        (int2) { 0, -strip_height / 2 }, (int2) { content_size.x, strip_height },
        (int2) { content_size.x, strip_height }, window_fill, window_outline);
    zox_set_unique_name(strip, "tabs");
    zox_add(strip, ActiveSingle);
    const entity pages = spawn_uic(world, prefab_element_frame, spawned.z, float2_half, (int2) { 0, -strip_height / 2 },
        content_size, content_size, (color) { 0, 0, 0, 0 }, (color) { 0, 0, 0, 0 });
    zox_set_unique_name(pages, "pages");
    entity views[2];
    for (byte t = 0; t < 2; t++) {
        const entity2 page = spawn_grid_page(world, pages, content_size);
        views[t] = page.x;
        spawn_datagrid_slots2_cells(world, page.y, cells[t], prefab_frame, prefab_icon, label_font_size, int2_zero,
            t == 0 ? zox_id(EquipFrame) : zox_id(BodyFrame), 0, parts[t]->data, parts[t]->size, 0, 0,
            (ClickEvent) { t == 0 ? data_ui_equipment_event : data_ui_body_event });
    }
    const char* names[2] = { "Gear", "Body" };
    int x = margin;
    for (byte t = 0; t < 2; t++) {
        const int button_width = (int) strlen(names[t]) * label_font_size + button_padding.x * 2;
        const entity2 button = spawn_button(world, prefab_button, strip, names[t],
            (int2) { x + button_width / 2, 0 }, int2_zero, (float2) { 0, 0.5f }, zox_alignment_centre,
            label_font_size, button_padding, button_fill, button_outline, button_font_fill, button_font_outline);
        zox_add(button.x, TabButton);
        zox_setv(button.x, ClickEvent, &on_click_window_tab);
        zox_set(button.x, Target, { views[t] });
        zox_setv(button.x, ChildIndex, t);
        zox_set(button.x, ActiveColor, { button_outline_active });
        zox_set(button.x, ActiveState, { t == active });
        if (t == active) {
            zox_add(button.x, ActiveStateDirty);
            zox_set_link(world, window, ScrollviewLink, views[t]);
        } else {
            zox_setv(views[t], Invisible, 1);
        }
        x += button_width + margin;
    }
    zox_add(window, MenuEquipment);
    zox_add(window, MenuBody);
    window_tabs_show_delayed(world, strip);
    dispose_entity_array_d(parts[0]);
    dispose_entity_array_d(parts[1]);
    return window;
}

entity spawn_player_menu_equipment(ecs* world, entity player) {
    return spawn_player_menu_parts(world, player, 0);
}

entity spawn_player_menu_body(ecs* world, entity player) {
    return spawn_player_menu_parts(world, player, 1);
}

byte is_frame_equip_item(ecs* world, entity frame) {
    return zox_valid(frame) && zox_has(frame, EquipFrame);
}

byte is_data_equip_item(ecs* world, entity data) {
    return zox_valid(data) && zox_has(data, EquipItem);
}
