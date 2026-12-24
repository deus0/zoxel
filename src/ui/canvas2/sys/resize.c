// todo: get dimensions off app using AppLink from Canvas, check it's dimensions
void set_layout_dirty_recursive(
    ecs* world,
    entity e)
{
    if (!zox_valid(e)) {
        return;
    }
    if (zox_has(e, LayoutPosition)) {
    }
    if (zox_has(e, LayoutSize)) {
        zox_add(e, LayoutSizeDirty);
    }
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            entity e2 = it.entities[i];
            set_layout_dirty_recursive(
                world,
                e2);
        }
    }
}

// an app's window or its split of it changed and its cameras are placed in it (viewport_resize_event took WindowSizeDirty
//  off): its canvases fill their part of it again, their contents laid out
void canvas_resize_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(WindowSize);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(WindowSize, window);
        zox_each_linked(world, AppLink, e, canvas) {
            if (!zox_has(canvas, Canvas) || !zox_has(canvas, ScreenToCanvas)) {
                continue;
            }
            const int2 size = screen_to_canvas_size(window->value, zox_getv(canvas, ScreenToCanvas));
            if (int2_equals(size, zox_getv(canvas, LayoutSize))) {
                continue;
            }
            zox_setv(canvas, LayoutSize, size);
            zox_setv(canvas, LayoutPosition, int2_half(size));
            iter it2 = zox_children(world, canvas);
            while (zox_children_next(it2)) {
                for (int j = 0; j < it2.count; j++) {
                    set_layout_dirty_recursive(world, it2.entities[j]);
                }
            }
            zox_add(canvas, Dirty);
        }
    }
}
