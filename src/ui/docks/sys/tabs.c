static void dock_layout(ecs* world, entity element, int2 position, int2 size) {
    if (!int2_equals(zox_getv(element, LayoutPosition), position) ||
        !int2_equals(zox_getv(element, LayoutSize), size)) {
        zox_setv(element, LayoutPosition, position);
        zox_setv(element, LayoutSize, size);
        zox_add(element, Dirty);
    }
}

// the strip's tabs from its left in the order they opened, narrower when they don't all fit
static void dock_tab_buttons_layout(ecs* world, entity strip, int width) {
    entity_array_d* buttons = zox_children_collect(world, strip, zox_id(DockTabButton));
    const int most = (width - dock_tab_gap) / int_max(1, (int) buttons->size) - dock_tab_gap;
    int left = dock_tab_gap;
    for (size_t i = 0; i < buttons->size; i++) {
        const entity button = buttons->data[i];
        const entity text = zox_get_child_by_id(world, button, zox_id(TextData));
        const byte closes = zox_get_link(world, button, DockTabLink) != 0;
        const int natural = dock_tab_width(zox_get(text, TextData)->length, closes);
        const int size = int_max(2 * dock_tab_close, int_min(most, natural));
        dock_layout(world, button, (int2) { left + size / 2, 0 }, (int2) { size, dock_tabs_height - 4 });
        zox_add(button, LayoutSizeDirty);
        zox_setv(text, TextFitWidth, size - closes * dock_tab_close);
        left += size + dock_tab_gap;
    }
    dispose_entity_array_d(buttons);
}

// the strip along the top of the docks' room (middle: its middle, from the canvas's), the contents under it; returns the
//  strip's height, 0 with none open
static int dock_tabs_layout(ecs* world, entity canvas, int2 middle, int2 room) {
    const entity strip = dock_tabs_strip(world, canvas);
    if (!strip) {
        return 0;
    }
    const int height = int_min(dock_tabs_height, room.y);
    entity_array_d* contents = zox_children_collect(world, canvas, zox_id(DockTab));
    const entity last = contents->size ? contents->data[contents->size - 1] : 0;
    for (size_t i = 0; i < contents->size; i++) {
        dock_layout(world, contents->data[i], (int2) { middle.x, middle.y - height / 2 }, (int2) { room.x, room.y - height });
        zox_add(contents->data[i], LayoutSizeDirty);
    }
    dispose_entity_array_d(contents);
    if (!last) {
        zox_delete(strip);
        return 0;
    }
    if (!zox_valid(zox_get_link(world, strip, ActiveLink))) {
        dock_tab_select(world, canvas, last);   // the picked one closed
    }
    dock_layout(world, strip, (int2) { middle.x, middle.y + room.y / 2 - height / 2 }, (int2) { room.x, height });
    zox_add(strip, LayoutSizeDirty);
    dock_tab_buttons_layout(world, strip, room.x);
    return height;
}
