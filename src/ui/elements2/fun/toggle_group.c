// A toggle group: a toggle (ToggleGroup) and its panel, the entities under it (ToggleGroupLinks: more toggles,
//  sliders, any rows of its list), shown while it's on, hidden while it's off; any window's list can hold one
//  - hidden, a row's gap closes (ListHidden) and its list lays out again: a ListFit list fits the rows shown (its
//    window shrinks with it, ListResizesParent), a scrolling one scrolls through the shown rows
//  - a group in a group: shown while both are on
//  - its toggle clicked (ActiveStateDirty) shows or hides them (eve/toggle_group.c)

// shown or hidden: its panel's rows, their lists laid out again
void toggle_group_show(ecs* world, entity toggle, byte shown) {
    zox_each_link(world, toggle, ToggleGroupLinks, row) {
        if (!zox_valid(row)) {
            continue;
        }
        const entity list = zox_get_parent(world, row);
        if (shown) {
            zox_remove(row, ListHidden);
        } else {
            zox_add(row, ListHidden);
        }
        // a scrolling list shows its rows as it scrolls (list_rows_render), any other's here
        if (!shown || !zox_valid(list) || !zox_has(list, ListVisible)) {
            set_children_render_disabled(world, row, !shown);
        }
        if (zox_valid(list) && zox_has(list, ListStart)) {
            zox_add(list, ListPositionDirty);
            zox_add(list, ListDirty);   // its scrollbar fits the rows shown
        }
        if (zox_has(row, ToggleGroup)) {
            toggle_group_show(world, row, shown && zox_getv(row, ActiveState));
        }
    }
}

// an entity put in a toggle's panel, indented under it in their list
void toggle_group_add(ecs* world, entity toggle, entity row) {
    zox_add(toggle, ToggleGroup);
    zox_link(world, toggle, ToggleGroupLinks, row);
    zox_setv(row, ListIndent, (zox_has(toggle, ListIndent) ? zox_getv(toggle, ListIndent) : 0) + 1);
}
