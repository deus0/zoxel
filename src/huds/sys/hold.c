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
        const float screen_size = hold_particles_screen_size(world, e);
        const float diameter = screen_size * (hold_particle_start_ratio +
            (hold_particle_end_ratio - hold_particle_start_ratio) * progress);
        zox_setv(effect, Position2, hold_particles_position(world, clicker->value, e));
        zox_setv(effect, Bounds2D, hold_particles_bounds(world, e, diameter));
        zox_setv(effect, Rotation2, zox_getv(effect, Rotation2) + zox_delta_time * 4);
    }
    zox_sys_on_end();
} zoxd_system(hold_particles_system);
