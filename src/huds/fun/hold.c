static float2 hold_particles_position(ecs* world, entity player, entity element) {
    entity devices[layouts2_children_capacity];
    const uint device_count = zox_get_children(world, player, devices, layouts2_children_capacity);
    for (uint i = 0; i < device_count; i++) {
        entity pointers[layouts2_children_capacity];
        const uint pointer_count = zox_get_children(world, devices[i], pointers, layouts2_children_capacity);
        for (uint j = 0; j < pointer_count; j++) {
            const entity pointer = pointers[j];
            if (!zox_has(pointer, ZevicePointerPosition) || !zox_has(pointer, Target) ||
                zox_getv(pointer, Target) != element)
            {
                continue;
            }
            const int2 at = zox_getv(pointer, ZevicePointerPosition);
            const entity canvas = zox_get_parent_by_id(world, element, zox_id(Canvas));
            CanvasViewport viewport;
            if (!int2_equals(at, int2_hidden) && get_canvas_viewport(world, canvas, &viewport) &&
                viewport.size.x > 0 && viewport.size.y > 0)
            {
                return (float2) {
                    ((at.x - viewport.position.x) / (float) viewport.size.x - 0.5f) * viewport.aspect_ratio,
                    (at.y - viewport.position.y) / (float) viewport.size.y - 0.5f
                };
            }
        }
    }
    return zox_getv(element, Position2);
}

static float2 hold_particles_bounds(ecs* world, entity element, float radius) {
    const entity canvas = zox_get_parent_by_id(world, element, zox_id(Canvas));
    CanvasViewport viewport;
    if (get_canvas_viewport(world, canvas, &viewport) && viewport.size.x > 0 && viewport.size.y > 0) {
        return (float2) { radius * viewport.aspect_ratio / viewport.size.x, radius / viewport.size.y };
    }
    return float2_zero;
}

static float hold_particles_screen_size(ecs* world, entity element) {
    const entity canvas = zox_get_parent_by_id(world, element, zox_id(Canvas));
    CanvasViewport viewport;
    if (get_canvas_viewport(world, canvas, &viewport)) {
        return fminf(viewport.size.x, viewport.size.y);
    }
    return 0;
}
