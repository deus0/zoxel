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
            if (!int2_equals(at, int2_hidden)) {
                return (float2) { at.x, at.y };
            }
        }
    }
    return zox_getv(element, Position2);
}

void hold_particles_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(HoldTime);
    zox_sys_in(Clicker);
    zox_sys_in(HoldEffectLink);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(HoldTime, held);
        zox_sys_i(Clicker, clicker);
        zox_sys_i(HoldEffectLink, effect_link);
        const entity effect = effect_link->value;
        if (!zox_valid(effect)) {
            continue;
        }
        const float progress = clampf(held->value / ui_hold_click_delay, 0, 1);
        const float radius = (8 + 32 * progress) * ui_scale;
        zox_setv(effect, Position2, hold_particles_position(world, clicker->value, e));
        zox_setv(effect, Bounds2D, float2_single(radius));
        zox_setv(effect, Rotation2, zox_getv(effect, Rotation2) + zox_delta_time * 4);
    }
    zox_sys_on_end();
} zoxd_system(hold_particles_system);
