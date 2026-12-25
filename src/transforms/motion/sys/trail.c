// NOTE: Assumes that target is a root transform
void trail_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(UITrail);
    zox_sys_out(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(UITrail, trail);
        zox_sys_o(Position3D, position);
        entity holder = ecs_get_target(world, e, FollowTargetLink, 0);
        if (!zox_valid(holder)) {
            continue;
        }
        // a dead one's stay where they are, fading (on_ui_owner_died)
        if (zox_has(e, TrailStack) && zox_has(e, Scale1) && !zox_has(holder, Dead)) {
            trail->value.y = trail_stack_ease(trail->value.y, trail_stack_height(world, e, holder));
        }
        float3 target_position = zox_getv(holder, Position3D);
        float3 bounds = zox_getv(holder, Bounds3D);
        float3 bounds_offset = (float3) { 0, bounds.y, 0 };
        position->value =
            float3_add(
                float3_add(
                    target_position,
                    bounds_offset
                ),
                trail->value
            );
    }
    zox_sys_on_end();
} zoxd_system(trail_system);
