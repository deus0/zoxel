void tap_particles_start_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity player = zox_getv(e, Clicker);
        if (!zox_valid(player) || zox_getv(player, DeviceMode) != zox_device_mode_touchscreen) {
            continue;
        }
        if (zox_has(e, HoldEffectLink) && zox_alive(zox_getv(e, HoldEffectLink))) {
            continue;
        }
        hold_particles_spawn(world, e, (color) { 255, 180, 64, 255 });
    }
}

void hold_particles_start_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_has(e, HoldEffectLink) && zox_alive(zox_getv(e, HoldEffectLink))) {
            continue;
        }
        hold_particles_spawn(world, e, (color) { 255, 180, 64, 255 });
    }
}
