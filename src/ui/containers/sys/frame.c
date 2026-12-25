// a slot's frame is coloured by what's in it, so an item, a skill and a pal are told apart: each kind of data's module gives
//  it an element style (spawn_data_frame_style); empty, or data with none, it's the plain Frame's
entity spawn_data_frame_style(ecs* world, entity kind, entity data_kind, color fill, color outline) {
    const entity e = spawn_element_style(world, kind, fill, outline);
    zox_setv(e, FrameDataKind, data_kind);
    return e;
}

static entity data_frame_style(ecs* world, entity data) {
    entity found = 0;
    iter it = zox_children(world, ui_style);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity style = it.entities[i];
            if (!found && zox_has(style, FrameDataKind) && zox_has_id(data, zox_getv(style, FrameDataKind))) {
                found = style;
            }
        }
    }
    return found;
}

// an icon's data changed (its DataUpdate)
void data_frame_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity frame = zox_get_parent(world, e), data = zox_get_link(world, e, DataLink);
        if (!zox_valid(frame) || !zox_has(frame, Frame) || !zox_valid(ui_style)) {
            continue;
        }
        const entity old = zox_get_link(world, frame, ElementStyleLink), own = zox_valid(data) ? data_frame_style(world, data) : 0;
        const entity style = own ? own : old ? element_style(world, zox_id(Frame)) : 0;
        if (!style || style == old) {
            continue;
        }
        zox_set_link(world, frame, ElementStyleLink, style);
        restyle_element(world, frame, style);
        if (zox_has(frame, ActiveState) && zox_getv(frame, ActiveState)) {
            zox_setv(frame, OutlineColor, zox_getv(frame, ActiveColor));    // the picked one's stays lit
        }
    }
}
