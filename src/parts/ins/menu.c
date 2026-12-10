color default_fill_color_frame_body = { 33, 63, 63, frame_alpha };

void fetch_slots_body_parts(ecs *world, entity_array_d* entities, entity e) {
    if (zox_has(e, BodySlot)) {
        entity_array_d_add(entities, e);
        // An empty attachment can receive a part, but has no attached branch to show.
        if (!zox_valid(zox_get_link(world, e, DataLink))) {
            return;
        }
    }
    entity slots[zox_children_capacity];
    uint length = zox_get_children_by_id(world, e, slots, zox_children_capacity, zox_id(Slot));
    for (uint k = 0; k < length; k++) {
        entity slot = slots[k];
        fetch_slots_body_parts(world, entities, slot);
    }
}

byte is_frame_body_part(ecs* world, entity frame) {
    return zox_valid(frame) && zox_has(frame, BodyFrame);
}

byte is_data_body_part(ecs* world, entity data) {
    return zox_valid(data) && zox_has(data, BodyPart);
}

void data_ui_body_event(ecs* world, ClickEventData event) {
    const entity mouse = get_player_data_mouse(world, event.clicker);
    if (!zox_valid(mouse)) {
        return;
    }
    const entity slot = zox_get_link(world, event.clicked, SlotLink);
    const entity data = zox_get_link(world, event.clicked, DataLink);
    const entity mouse_data = zox_get_link(world, mouse, DataLink);
    if (zox_valid(mouse_data) && !zox_has(mouse_data, BodyPart)) {
        return;
    }
    if (!zox_valid(mouse_data) && zox_valid(data) && !is_slot_children_empty(world, slot)) {
        return;
    }
    if (zox_valid(mouse_data) && !zox_valid(data) && is_slot_parent_empty(world, slot)) {
        return;
    }
    const entity any_data = zox_valid(data) ? data : mouse_data;
    if (data_ui_click_transfer(world, mouse, event.clicked)) {
        zox_set(zox_get_parent(world, any_data), BodyDirty, { zox_generate_body_start });
    }
}
