void hold_particles_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(HoldTime);
    zox_sys_in(HoldEffectLink);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(HoldTime, held);
        zox_sys_i(HoldEffectLink, effect_link);
        const entity effect = effect_link->value;
        if (!zox_valid(effect)) {
            continue;
        }
        const float progress = clampf(held->value / ui_hold_click_delay, 0, 1);
        if (progress >= 0.2f) {
            const color tint = { 64, 240, 220, 255 };
            if (!color_equals(zox_getv(effect, Color), tint)) {
                zox_setv(effect, Color, tint);
                iter particles = zox_children(world, effect);
                while (zox_children_next(particles)) {
                    for (int i = 0; i < particles.count; i++) {
                        const entity particle = particles.entities[i];
                        zox_setv(particle, FillColor, tint);
                        zox_setv(particle, OutlineColor, ((color) { 128, 255, 250, tint.a }));
                    }
                }
            }
        }
        const float screen_size = hold_particles_screen_size(world, e);
        const float diameter = screen_size * (ui_finger_diameter_ratio +
            (hold_particle_end_ratio - ui_finger_diameter_ratio) * progress);
        zox_setv(effect, Position2, hold_particles_position(world, e));
        zox_setv(effect, Bounds2D, hold_particles_bounds(world, e, diameter));
        zox_setv(effect, Rotation2, zox_getv(effect, Rotation2) + zox_delta_time * 4);
    }
    zox_sys_on_end();
} zoxd_system(hold_particles_system);
