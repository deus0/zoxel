// The window's list, filled from its log on Dirty: opened, scrolled, resized, filtered or a line added
//  - the newest line last; at the bottom it follows the log (ListStartLink the log itself), scrolled up it stays on
//    the line it's on

// places a row's text from its left edge (an element's position is its middle)
static void game_log_row_text(ecs* world, entity label, int left, byte font, int length) {
    zox_setv(label, LayoutPosition, ((int2) { left + length * font / 2, 0 }));
    zox_add(label, LayoutSizeDirty);
}

// an entry's time and text in a row, or a new row's (row 0); without an entry it's blank, hidden
static entity game_log_row(ecs* world, entity list, entity log, entity row, entity entry, int index) {
    if (row && !entry) {
        return row;
    }
    const byte font = zox_getv(list, ElementFontSize);
    const byte2 padding = zox_getv(list, TextPadding);
    const entity kind = entry ? game_log_entry_kind(world, entry) : zox_id(Header);
    char clock[8] = "";
    char* text = entry ? get_zext_text(zox_get(entry, TextData)) : NULL;
    const char* shown = text ? text : "";
    // the time as its line, fainter
    color faint = style_font(world, kind);
    faint.a = 150;
    if (entry) {
        game_log_clock_text(world, log, zox_getv(entry, GameLogTime), clock, sizeof(clock));
    }
    entity time, label;
    if (row) {
        time = zox_get_child_by_id(world, row, zox_id(GameLogTime));
        label = zox_get_child_by_id(world, row, zox_id(TextLabel));
        set_entity_text_fill(world, time, faint);
        set_entity_text(world, time, clock);
        set_entity_text_fill(world, label, style_font(world, kind));
        set_entity_text(world, label, shown);
    } else {
        const int2 size = { game_log_columns * font + padding.x * 2, font + padding.y * 2 };
        const entity2 button = spawn_button(world, prefab_button, list, clock, int2_zero, size, float2_half,
            zox_alignment_centre, font, byte2_zero, color_clear, color_clear,
            faint, style_font_outline(world, kind));
        row = button.x;
        time = button.y;
        zox_setv(row, ChildIndex, index);
        zox_add(row, ListSlot);
        zox_setv(time, Anchor, ((float2) { 0, 0.5f }));
        zox_setv(time, GameLogTime, 0);
        label = spawn_text(world, prefab_text, row, int2_zero, (float2) { 0, 0.5f }, font, zox_alignment_centre,
            byte2_zero, shown, style_font(world, kind), style_font_outline(world, kind));
        zox_add(label, TextLabel);
    }
    game_log_row_text(world, time, padding.x, font, strlen(clock));
    game_log_row_text(world, label, padding.x + 6 * font, font, strlen(shown));
    free(text);
    return row;
}

void game_log_list_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity list = it->entities[i];
        const entity log = zox_get_link(world, list, GameLogLink);
        const entity filter = zox_get_link(world, list, GameLogFilter);
        const entity anchor = zox_get_link(world, list, ListStartLink);
        const ordered_children entries = zox_get_ordered_children(world, log);
        int count = 0, first = 0;
        for (int j = 0; j < entries.length; j++) {
            if (entries.value[j] == anchor) {
                first = count;
            }
            count += !filter || zox_has_id(entries.value[j], filter);
        }
        const int last = int_max(0, count - zox_getv(list, ListVisible));
        const int start = virtual_list_start(world, list, count, log && anchor == log ? last : first);
        VirtualListPage page = { 0 };
        const byte spawns = virtual_list_prepare_slots(world, list, &page);
        entity top = 0;
        int index = 0;
        for (int j = 0; page.filled < page.capacity; j++) {
            const entity entry = j < entries.length ? entries.value[j] : 0;
            if (entry && ((filter && !zox_has_id(entry, filter)) || index++ < start)) {
                continue;
            }
            top = top ? top : entry;
            page.slots[page.filled] = game_log_row(world, list, log, spawns ? 0 : page.slots[page.filled], entry, page.filled);
            virtual_list_bind(world, &page, entry);
        }
        virtual_list_finish(world, list, &page, start == last ? log : top, count, start);
    }
}

// a line added: the open windows on its log show it
static void game_log_lists_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_each_linked(world, GameLogLink, zox_get_parent(world, it->entities[i]), list) {
            zox_add(list, Dirty);
        }
    }
}
