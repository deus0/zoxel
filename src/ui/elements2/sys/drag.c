// if pixel position moves, update real position
// if it updates, also update any childrens positions too
// has to also move children and their children

// a resized window's centre on one axis, its edge opposite the handle kept: sign 1 grows from the low edge (a right
//  or top handle), -1 from the high one; whole pixels, so an odd change moves that edge half a pixel, back on the next
//  odd change (alternating by its size's parity), never creeping
static inline int drag_resize_centre(int position, int size, int resized, int sign) {
    int edge = 2 * position - sign * size;     // twice the kept edge
    if ((resized - size) & 1) {
        edge += size & 1 ? 1 : -1;
    }
    return (edge + sign * resized) / 2;
}

void element_drag_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0 || is_log_dragging;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(DraggableState);
    zox_sys_in(DraggingDelta);
    //zox_sys_in(DraggedLink);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(DraggableState, state);
        zox_sys_i(DraggingDelta, delta);
        //zox_sys_i(DraggedLink, dragged);
        if (!state->value) {
            continue;
        }
        if (!delta->value.x && !delta->value.y) {
            continue;
        }
        entity dragged = zox_get_link(world, e, DraggedLink);
        if (zox_has(e, DragResizes)) {
            if (!zox_valid(dragged) || !zox_has(dragged, LayoutSize)) {
                continue;
            }
            const float2 anchor = zox_getv(e, Anchor);
            const int2 before = zox_getv(dragged, LayoutSize);
            // a side changes one axis, a corner both; the opposite edge stays (drag_resize_centre)
            const int2 sign = { anchor.x == 0 ? -1 : anchor.x == 1 ? 1 : 0, anchor.y == 0 ? -1 : anchor.y == 1 ? 1 : 0 };
            int2 size = before;
            if (sign.x) {
                size.x = int_max(120, before.x + sign.x * delta->value.x);
            }
            if (sign.y) {
                size.y = int_max(80, before.y + sign.y * delta->value.y);
            }
            // no larger than its canvas (window_canvas_fit keeps it on it)
            const entity canvas = zox_get_parent_by_id(world, dragged, zox_id(Canvas));
            if (zox_valid(canvas)) {
                const int2 canvas_size = zox_getv(canvas, LayoutSize);
                size.x = int_min(size.x, int_max(before.x, canvas_size.x));
                size.y = int_min(size.y, int_max(before.y, canvas_size.y));
            }
            int2 position = zox_getv(dragged, LayoutPosition);
            if (sign.x) {
                position.x = drag_resize_centre(position.x, before.x, size.x, sign.x);
            }
            if (sign.y) {
                position.y = drag_resize_centre(position.y, before.y, size.y, sign.y);
            }
            if (!int2_equals(size, before)) {
                zox_setv(dragged, LayoutSize, size);
                zox_setv(dragged, LayoutPosition, position);
                zox_add(dragged, Dirty);
            }
            continue;
        }
        entity e2 = !dragged ? e : dragged;
        // TODO: We should check new position equals before setting
        zox_muter(e2, LayoutPosition, position);
        int2 new_position = position->value;
        new_position.x += delta->value.x;
        new_position.y += delta->value.y;
        // Limits position
        if (zox_has(e2, BoundToParent)) {
            entity dragged_parent = zox_get_parent(world, e2);
            const int4 constraints = bound_to_parent(zox_getv(dragged_parent, LayoutSize), zox_getv(e2, LayoutSize),
                zox_getv(e2, Anchor));
            bound_position2(&new_position, constraints);
            if (dbg_log) {
                zox_log("[%s] is Parent Bound [%s] by x[%i-%i] y[%i-%i]", zox_getn(e2), zox_getn(dragged_parent), constraints.x, constraints.y, constraints.z, constraints.w);
            }
        } else if (zox_has(e2, LayoutConstraints)) {
            int4 constraints = zox_getv(e2, LayoutConstraints);
            bound_position2(&new_position, constraints);
            if (dbg_log) {
                zox_log("   - bounded by [%s] by x[%i-%i] y[%i-%i]", zox_getn(e2), constraints.x, constraints.y, constraints.z, constraints.w);
            }
        }
        if (!int2_equals(position->value, new_position)) {
            position->value = new_position;
            if (dbg_log) {
                zox_log("> dragging [%s] by %ix%i", zox_getn(e), delta->value.x, delta->value.y);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(element_drag_system);
