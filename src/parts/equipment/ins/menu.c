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
    fetch_slots_body_parts(world, parts[0], chest_slot);
    fetch_equip_slots_parts(world, parts[1], chest_slot);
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
        int cell_indices[parts[t]->size];
        parts_slot_cells(world, character, parts[t]->data, parts[t]->size, cells[t], cell_indices);
        spawn_datagrid_slots2_cells(world, page.y, cells[t], prefab_frame, prefab_icon, label_font_size, int2_zero,
            t == 0 ? zox_id(BodyFrame) : zox_id(EquipFrame), 0, parts[t]->data, parts[t]->size, 0, 0,
            (ClickEvent) { t == 0 ? data_ui_body_event : data_ui_equipment_event }, cell_indices);
    }
    const char* names[2] = { "Body", "Gear" };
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
    zox_link(world, player, PartsWindowLink, window);
    window_tabs_show_delayed(world, strip);
    dispose_entity_array_d(parts[0]);
    dispose_entity_array_d(parts[1]);
    return window;
}

entity spawn_player_menu_equipment(ecs* world, entity player) {
    return spawn_player_menu_parts(world, player, 1);
}

entity spawn_player_menu_body(ecs* world, entity player) {
    return spawn_player_menu_parts(world, player, 0);
}

static byte parts_window_active_tab(ecs* world, entity e) {
    if (zox_has(e, TabButton) && zox_getv(e, ActiveState)) {
        return zox_getv(e, ChildIndex);
    }
    iter children = zox_children(world, e);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const byte active = parts_window_active_tab(world, children.entities[i]);
            if (active) {
                return active;
            }
        }
    }
    return 0;
}

static entity parts_frame_slot(ecs* world, entity frame) {
    const entity icon = zox_get_child_by_id(world, frame, zox_id(Icon));
    return zox_valid(icon) ? zox_get_link(world, icon, SlotLink) : 0;
}

static byte parts_slot_in(const entity* slots, int count, entity slot) {
    for (int i = 0; i < count; i++) {
        if (slots[i] == slot) {
            return 1;
        }
    }
    return 0;
}

static void parts_grid_refresh(ecs* world, entity character, entity grid, entity* slots, int count, entity frame_id,
    ClickEvent on_click)
{
    if (!zox_valid(grid) || !zox_has(grid, GridSize)) {
        return;
    }
    const byte2 cells = zox_getv(grid, GridSize);
    int indices[count];
    parts_slot_cells(world, character, slots, count, cells, indices);
    for (int i = 0; i < count; i++) {
        entity frame = 0;
        iter children = zox_children(world, grid);
        while (zox_children_next(children)) {
            for (int j = 0; j < children.count; j++) {
                if (parts_frame_slot(world, children.entities[j]) == slots[i]) {
                    frame = children.entities[j];
                }
            }
        }
        if (zox_valid(frame)) {
            zox_setv(frame, ChildIndex, indices[i]);
        } else {
            spawn_datagrid_slot_cell(world, grid, prefab_frame, prefab_icon, 5 * ui_scale, int2_zero, frame_id, 0,
                slots[i], indices[i], 0, 0, on_click);
        }
    }
    iter children = zox_children(world, grid);
    while (zox_children_next(children)) {
        for (int j = 0; j < children.count; j++) {
            const entity slot = parts_frame_slot(world, children.entities[j]);
            if (!zox_alive(slot) || !parts_slot_in(slots, count, slot)) {
                zox_delete(children.entities[j]);
            }
        }
    }
    zox_add(grid, LayoutSizeDirty);
    zox_add(grid, ListPositionDirty);
}

static void parts_window_refresh_grids(ecs* world, entity window, entity character, entity* body, int body_count,
    entity* gear, int gear_count)
{
    iter children = zox_children(world, window);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity button = children.entities[i];
            if (zox_has(button, TabButton)) {
                const entity view = zox_getv(button, Target);
                const entity grid = zox_valid(view) ? zox_get_link(world, view, ListUILink) : 0;
                const byte tab = zox_getv(button, ChildIndex);
                parts_grid_refresh(world, character, grid, tab ? gear : body, tab ? gear_count : body_count,
                    tab ? zox_id(EquipFrame) : zox_id(BodyFrame),
                    (ClickEvent) { tab ? data_ui_equipment_event : data_ui_body_event });
            } else {
                parts_window_refresh_grids(world, button, character, body, body_count, gear, gear_count);
            }
        }
    }
}

void parts_window_refresh(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_remove(e, PartsDirty);
        const entity player = zox_get_link(world, e, PlayerLink);
        const entity window = zox_valid(player) ? zox_get_link(world, player, PartsWindowLink) : 0;
        const entity character = zox_valid(player) ? zox_get_link(world, player, CharacterLink) : 0;
        const entity chest = zox_valid(character) ? zox_get_child_by_id(world, character, zox_id(Body)) : 0;
        if (!zox_valid(window) || !zox_valid(chest)) {
            continue;
        }
        entity_array_d* body = create_entity_array_d(1);
        entity_array_d* gear = create_entity_array_d(1);
        fetch_slots_body_parts(world, body, chest);
        fetch_equip_slots_parts(world, gear, chest);
        parts_window_refresh_grids(world, window, character, body->data, body->size, gear->data, gear->size);
        dispose_entity_array_d(body);
        dispose_entity_array_d(gear);
    }
    zox_sys_on_end();
} zoxd_system(parts_window_refresh);

byte is_frame_equip_item(ecs* world, entity frame) {
    return zox_valid(frame) && zox_has(frame, EquipFrame);
}

byte is_data_equip_item(ecs* world, entity data) {
    return zox_valid(data) && zox_has(data, EquipItem);
}
