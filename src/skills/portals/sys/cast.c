// shoots a portal ball, the skill's next one after its other
void portal_cast_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Activate);
    zox_sys_out(PortalSlot);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Activate, active);
        zox_sys_o(PortalSlot, slot);
        if (active->value != zox_dirty_active) {
            continue;
        }
        const entity user = zox_get_parent(world, e);
        if (!zox_valid(user) || zox_has(user, Dead) || !skill_pay_cost(world, e, user)) {
            continue;
        }
        float3 position;
        float4 rotation;
        portal_cast_aim(world, user, &position, &rotation);
        const entity ball = spawn_projectile(world, prefab_portal_ball, user, e, position, rotation, portal_ball_size, portal_ball_speed, 0,
            portal_cast_colors[slot->value]);
        if (ball) {
            zox_setv(ball, PortalSlot, slot->value);
            slot->value = !slot->value;
            zox_modified(e, PortalSlot);    // saved
        }
    }
    zox_sys_on_end();
} zoxd_system(portal_cast_system);
