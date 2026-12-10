// A 2D tooltip's position is its top right corner (MeshAlignment).
// Prefer below the pointer or selected element, then flip and clamp to its own canvas.
#define tooltip_gap 2

static int2 tooltip_fit_position(int4 target, int2 size, int2 canvas_size, byte pointer) {
    int2 corner = { target.y - (pointer ? tooltip_gap : 0), target.z - tooltip_gap };
    if (corner.x < size.x) {
        corner.x = pointer ? target.y + tooltip_gap + size.x : target.x + size.x;
    }
    if (corner.y < size.y) {
        corner.y = target.w + tooltip_gap + size.y;
    }
    corner.x = int_clamp(corner.x, int_min(size.x, canvas_size.x), canvas_size.x);
    corner.y = int_clamp(corner.y, int_min(size.y, canvas_size.y), canvas_size.y);
    return corner;
}

void tooltip_position_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Anchor);
    zox_sys_out(LayoutPosition);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Anchor, anchor);
        zox_sys_o(LayoutPosition, position);
        const entity canvas = zox_get_parent_by_id(world, e, zox_id(Canvas));
        const entity player = zox_valid(canvas) ? zox_get_link(world, canvas, PlayerLink) : 0;
        if (!zox_valid(player) || !zox_has(player, DeviceMode)) {
            continue;
        }
        const int2 canvas_size = zox_getv(canvas, LayoutSize);
        CanvasViewport viewport;
        if (canvas_size.x <= 0 || !get_canvas_viewport(world, canvas, &viewport) ||
            viewport.size.x <= 0 || viewport.size.y <= 0) {
            continue;
        }
        const byte mode = zox_getv(player, DeviceMode);
        const byte navigating = mode == zox_device_mode_gamepad || mode == zox_device_mode_touchscreen ||
            (keyboard_navigation_mode && mode == zox_device_mode_keyboardmouse);
        int4 screen;
        if (navigating) {
            const entity ui = zox_get_link(world, e, TooltipLink);
            if (!zox_valid(ui) || !zox_has(ui, Position2) || !zox_has(ui, LayoutSize)) {
                continue;
            }
            screen = get_element_pointer_bounds(world, &viewport, ui, zox_getv(ui, Position2), zox_getv(ui, LayoutSize));
        } else {
            const entity pointer = zox_get_link(world, e, ZeviceLink);
            if (!zox_valid(pointer) || !zox_has(pointer, ZevicePointerPosition) || zox_has(pointer, Disabled)) {
                continue;
            }
            const int2 point = zox_getv(pointer, ZevicePointerPosition);
            screen = (int4) { point.x, point.x, point.y, point.y };
        }
        const float2 scale = { (float) canvas_size.x / viewport.size.x, (float) canvas_size.y / viewport.size.y };
        const int4 target = {
            (int) ((screen.x - viewport.position.x) * scale.x), (int) ((screen.y - viewport.position.x) * scale.x),
            (int) ((screen.z - viewport.position.y) * scale.y), (int) ((screen.w - viewport.position.y) * scale.y)
        };
        int2 output = tooltip_fit_position(target, zox_getv(e, LayoutSize), canvas_size, !navigating);
        output.x -= anchor->value.x * canvas_size.x;
        output.y -= anchor->value.y * canvas_size.y;
        if (!int2_equals(position->value, output)) {
            position->value = output;
        }
    }
    zox_sys_on_end();
} zoxd_system(tooltip_position_system);
