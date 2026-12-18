// a list's rows fit a width (its window's, when the window doesn't grow to them: a 3D one, window_rows_fit): a row
//  wider than it is cut to it, its text's font shrunk so the whole label fits (TextFit, text_fit_system), its height kept
void list_rows_fit_width(ecs* world, entity list, int width) {
    iter it = zox_children(world, list);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity row = it.entities[i];
            if (!zox_has(row, LayoutSize) || zox_getv(row, LayoutSize).x <= width) {
                continue;
            }
            zox_setv(row, LayoutSize, ((int2) { width, zox_getv(row, LayoutSize).y }));
            zox_add(row, LayoutSizeDirty);
            const entity text = zox_get_child_by_id(world, row, zox_id(TextData));
            if (!text || !zox_has(text, TextFontSize)) {
                continue;
            }
            if (!zox_has(text, TextFitFontSize)) {
                zox_setv(text, TextFitFontSize, zox_getv(text, TextFontSize));   // its full size, before it's fitted
            }
            zox_add(text, TextFit);
            zox_setv(text, TextFitWidth, width);
        }
    }
}
