// A zero item used by the current swing stays until its motion ends; deleting it at the hit lowered the held arm early.
static byte quantity_zero_swinging(ecs* world, entity item) {
    const entity skeleton = get_skeleton(world, zox_get_parent(world, item));
    if (!zox_valid(skeleton) || zox_getv(skeleton, SwingAction) != item) {
        return 0;
    }
    const double start = zox_getv(skeleton, SwingStart);
    const float speed = zox_getv(skeleton, SwingSpeed);
    const double passed = zox_current_time - start;
    return start > 0 && speed > 0 && passed >= 0 && passed < speed;
}

void quantity_zero_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Quantity);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Quantity, quantity);
        if (!quantity->value && !quantity_zero_swinging(world, e)) {
            zox_delete(e);
        }
    }
    zox_sys_on_end();
} zoxd_system(quantity_zero_system);
