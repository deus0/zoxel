// a slot's frame is coloured by what's in it, so an item, a skill and a pal are told apart: each kind of data's module gives
//  it an element style (spawn_data_frame_style); empty, or data with none, it's the plain Frame's
//  - hue: the kind's strong colour. Idle it's a dark well with a quiet edge of it; a picked slot takes it whole, its edge
//    lighter (SelectedFillColor, ActiveColor: actions/ui/sys/lit.c)
entity spawn_data_frame_style(ecs* world, entity kind, entity data_kind, color hue) {
    const color dark = { hue.r / 5, hue.g / 5, hue.b / 5, 150 }, edge = { hue.r, hue.g, hue.b, 110 };
    const color light = color_mix(hue, color_white, 0.5f);
    const entity e = spawn_element_style(world, kind, dark, edge);
    set_style_selected(world, e, hue, light, light);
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
        const entity style = own ? own : element_style(world, zox_id(Frame));
        if (!style || style == old) {
            continue;
        }
        if (zox_has(e, IconOn)) {
            zox_remove(e, IconOn);      // another kind of data in it: its module says if it's on
        }
        zox_set_link(world, frame, ElementStyleLink, style);
        restyle_element(world, frame, style);
        if (zox_has(frame, ActiveState) && zox_getv(frame, ActiveState)) {
            zox_setv(frame, OutlineColor, zox_getv(frame, ActiveColor));    // the picked one's stays lit
        }
    }
}
