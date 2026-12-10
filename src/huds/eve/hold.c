void tap_particles_start_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity player = zox_getv(e, Clicker);
        if (!zox_valid(player) || (zox_getv(player, DeviceMode) != zox_device_mode_touchscreen && !zox_dbg_touch_with_mouse)) {
            continue;
        }
        clear_hold_effect(world, e);
        hold_particles_spawn(world, e);
    }
}

void hold_particles_star_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity player = zox_getv(e, Clicker);
        if (zox_valid(player) && (zox_getv(player, DeviceMode) == zox_device_mode_touchscreen || zox_dbg_touch_with_mouse)) {
            hold_particles_star(world, e);
        }
    }
}
