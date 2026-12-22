// Pan views (fun/pan.c): right pressed in one drags it until released, the wheel zooms the one under the pointer; let go
//  without dragging it's a right click (RightClick, its PanMenuPoint): who owns the view observes it (its menu)
//  - the topmost under the pointer (its Layer), unless ui unrelated to it is over it (as the scrollview wheel)
//  - input only tags it, so it runs on worker threads; an observer spawns the menu at the merge
void pan_view_input_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZevicePointerRight);
    zox_sys_in(ZevicePointerPosition);
    zox_sys_in(ZevicePointerDelta);
    zox_sys_in(ZeviceWheel);
    zox_sys_in(Target);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZevicePointerRight, right);
        zox_sys_i(ZevicePointerPosition, pointer);
        zox_sys_i(ZevicePointerDelta, delta);
        zox_sys_i(ZeviceWheel, wheel);
        zox_sys_i(Target, target);
        const byte held = devices_get_pressed(right->value);
        const byte pressed = devices_get_pressed_this_frame(right->value);
        const entity device = zox_get_parent(world, e);
        const entity player = zox_valid(device) ? zox_get_parent(world, device) : 0;
        const entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
        CanvasViewport viewport;
        const byte has_viewport = get_canvas_viewport(world, canvas, &viewport);
        // pointer pixels to the canvas's: they differ when the canvas is drawn bigger or smaller than it is
        const int2 canvas_size = has_viewport ? zox_getv(canvas, LayoutSize) : int2_zero;
        const float2 scale = has_viewport && viewport.size.x && viewport.size.y ?
            (float2) { canvas_size.x / (float) viewport.size.x, canvas_size.y / (float) viewport.size.y } : float2_one;
        const int2 moved = { (int) roundf(delta->value.x * scale.x), (int) roundf(delta->value.y * scale.y) };
        entity under = 0;
        int top_layer = -1;
        int2 local = int2_zero;
        zox_sys_query_begin();
        while (zox_sys_query_loop()) {
            zox_sys_begin_2();
            zox_sys_in_2(Position2);
            zox_sys_in_2(LayoutSize);
            for (int j = 0; j < it2.count; j++) {
                zox_sys_i_2(Position2, position2);
                zox_sys_i_2(LayoutSize, size2);
                const entity list = it2.entities[j];
                // dragging it: on with the button held, let go after
                if (zox_get_link(world, list, PanDraggerLink) == e) {
                    const int travelled = zox_has(list, PanMoved) ? zox_getv(list, PanMoved) : 0;
                    if (held) {
                        if (moved.x || moved.y) {
                            pan_view_pan(world, list, moved);
                            zox_setv(list, PanMoved, travelled + abs(moved.x) + abs(moved.y));
                        }
                    } else {
                        zox_unlink(world, list, PanDraggerLink, e);
                        // a right click: let go where it was pressed (a few pixels' shake), its point for who observes it
                        if (travelled < 4) {
                            const int4 bounds = get_element_pointer_bounds(world, &viewport, list, position2->value, size2->value);
                            const int2 at = { (int) roundf((pointer->value.x - (bounds.x + bounds.y) / 2) * scale.x),
                                (int) roundf((pointer->value.y - (bounds.z + bounds.w) / 2) * scale.y) };
                            zox_setv(list, PanMenuPoint, pan_view_point(world, list, at));
                            zox_setv(list, Clicker, player);
                            zox_add(list, RightClick);
                        }
                    }
                }
                if (!has_viewport || (!pressed && !wheel->value.y) ||
                    zox_get_parent_by_id(world, list, zox_id(Canvas)) != canvas ||
                    (zox_has(list, Invisible))) {
                    continue;
                }
                const int4 bounds = get_element_pointer_bounds(world, &viewport, list, position2->value, size2->value);
                const int layer = zox_has(list, Layer) ? zox_getv(list, Layer) : 0;
                if (is_in_pointer_bounds(bounds, pointer->value) && layer > top_layer) {
                    top_layer = layer;
                    under = list;
                    local = (int2) { (int) roundf((pointer->value.x - (bounds.x + bounds.y) / 2) * scale.x),
                        (int) roundf((pointer->value.y - (bounds.z + bounds.w) / 2) * scale.y) };
                }
            }
        }
        zox_sys_query_end();
        if (!under || (zox_valid(target->value) && !is_ui_within(world, target->value, under) &&
            !is_ui_within(world, under, target->value))) {
            continue;
        }
        if (pressed) {
            zox_set_link(world, under, PanDraggerLink, e);
            zox_setv(under, PanMoved, 0);
        }
        if (wheel->value.y) {
            pan_view_zoom(world, under, wheel->value.y > 0 ? 1 : -1, local);
        }
    }
    zox_sys_on_end();
} zoxd_system(pan_view_input_system);

// a ScaleToFit resized (a window's body: an id card, a mirror): its contents scale to fit it, by the least of its width
//  and height over the size they were made for (its PanBase), as a pan view's zoom places them (fun/pan.c)
void scale_to_fit_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(LayoutSize);
    zox_sys_in(PanBase);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(LayoutSize, size);
        zox_sys_i(PanBase, base);
        if (base->value.z <= 0 || base->value.w <= 0) {
            continue;
        }
        const float zoom = fminf(size->value.x / (float) base->value.z, size->value.y / (float) base->value.w);
        pan_view_place_children(world, e, zoom);
    }
    zox_sys_on_end();
} zoxd_system(scale_to_fit_system);

// One clipped surface, regenerated on resize, zoom or theme changes. Panning
// shifts it by a fraction of a tile and never uploads another texture.
void pan_grid_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(PanGridPeriod);
    zox_sys_out(LayoutPosition);
    zox_sys_out(LayoutSize);
    zox_sys_out(TextureSize);
    zox_sys_out(TextureData);
    const color fill = style_fill(world, zox_id(WorkspaceSurface));
    const color dotted = style_outline(world, zox_id(WorkspaceSurface));
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(PanGridPeriod, period);
        zox_sys_o(LayoutPosition, at);
        zox_sys_o(LayoutSize, size);
        zox_sys_o(TextureSize, texture);
        zox_sys_o(TextureData, pixels);
        const entity list = zox_get_parent(world, e);
        const int2 viewport = zox_getv(list, LayoutSize);
        if (viewport.x <= 0 || viewport.y <= 0) {
            continue;
        }
        const int step = int_max(6, pan_scale(24, zox_getv(list, ListZoom)));
        const int x = zox_getv(list, ListScrollX), y = zox_getv(list, ListScrollY);
        const int2 position = { x - x % step, -(y - y % step) };
        if (!int2_equals(at->value, position)) {
            zox_setv(e, LayoutPosition, position);
        }
        const int2 extent = { viewport.x + 2 * step, viewport.y + 2 * step };
        const int center = extent.x / 2 + extent.y / 2 * extent.x;
        if (period->value == step && int2_equals(texture->value, extent) && pixels->length &&
            color_equal(pixels->value[center + 3], fill) && color_equal(pixels->value[center], dotted)) {
            continue;
        }
        period->value = step;
        size->value = extent;
        texture->value = extent;
        resize_TextureData(pixels, (uint) extent.x * extent.y);
        for (uint p = 0; p < pixels->length; p++) {
            pixels->value[p] = fill;
        }
        const int dot = step >= 18 ? 2 : 1;
        for (int row = extent.y / 2 % step; row < extent.y - dot; row += step) {
            for (int column = extent.x / 2 % step; column < extent.x - dot; column += step) {
                for (int dy = 0; dy < dot; dy++) {
                    for (int dx = 0; dx < dot; dx++) {
                        pixels->value[column + dx + (row + dy) * extent.x] = dotted;
                    }
                }
            }
        }
        zox_add(e, LayoutSizeDirty);
        zox_add(e, TextureDirty);
    }
    zox_sys_on_end();
} zoxd_system(pan_grid_system);
