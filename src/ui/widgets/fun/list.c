// a list's rows fit a width (its window's, when the window doesn't grow to them: a 3D one, window_rows_fit): a row
//  wider than it is cut to it, its height kept; every row's text fits inside its own row, its font shrunk so the whole
//  label shows (TextFit, text_fit_system: a slider's value changes its text, it refits)
//  - inside its frame's ends: a row's corners are cut in (bevels), so its glyphs keep a quarter of its height clear at
//      each end, its padding counting (a cut row's label, a slider's name and value, touched or ran past its frame on
//      a headset)
//  - a text that sizes its row (TextFitParent, an input field) is only kept within the width
void list_rows_fit_width(ecs* world, entity list, int width) {
    iter it = zox_children(world, list);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity row = it.entities[i];
            if (!zox_has(row, LayoutSize)) {
                continue;
            }
            int2 size = zox_getv(row, LayoutSize);
            if (size.x > width) {
                size.x = width;
                zox_setv(row, LayoutSize, size);
                zox_add(row, LayoutSizeDirty);
            }
            const entity text = zox_get_child_by_id(world, row, zox_id(TextData));
            if (!text || !zox_has(text, TextFontSize)) {
                continue;
            }
            const byte sizes_row = zox_has(text, TextFitParent);
            const int clear = int_max(0, size.y / 4 - zox_getv(text, TextPadding).x);   // past its padding, each end
            const int fit = sizes_row ? width : int_max(1, size.x - 2 * clear);
            if (!zox_has(text, TextFitFontSize)) {
                zox_setv(text, TextFitFontSize, zox_getv(text, TextFontSize));   // its full size, before it's fitted
            }
            zox_add(text, TextFit);
            if (!zox_has(text, TextFitWidth) || zox_getv(text, TextFitWidth) != fit) {
                zox_setv(text, TextFitWidth, fit);
            }
        }
    }
}

// a list's rows shown as it scrolls: ListVisible of them from its ListStart (a grid's by rows), counted in shown
//  rows; a hidden one (ListHidden: a toggle group's while it's off) never shows, nor any while hidden is set
void list_rows_render(ecs* world, entity list, const entity* children, uint count, int start, int visible, byte hidden) {
    const int columns = zox_has(list, GridSize) ? int_max(1, zox_getv(list, GridSize).x) : 1;
    const uint first = start * columns, end = (start + visible) * columns;
    uint shown = 0;
    for (uint k = 0; k < count; k++) {
        const byte row_hidden = zox_has(children[k], ListHidden);
        const uint at = row_hidden ? 0 : shown++;
        set_children_render_disabled(world, children[k], hidden || row_hidden || at < first || at >= end);
    }
}
