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
        if (zox_has(effect, DestroyInTime)) {
            zox_remove(effect, DestroyInTime);
            zox_setv(effect, ParticleEmitLimit, 0);
        }
        const float progress = clampf(held->value / ui_hold_click_delay, 0, 1);
        if (progress >= 0.2f) {
            zox_setv(effect, Color, ((color) { 64, 240, 220, 255 }));
        }
        const float screen_size = hold_particles_screen_size(world, e);
        const float diameter = screen_size * (touch_ripple_start_ratio +
            (touch_ripple_end_ratio - touch_ripple_start_ratio) * zox_ease(zox_ease_out, progress));
        zox_setv(effect, Position2, hold_particles_position(world, e));
        zox_setv(effect, ParticleRing, hold_particles_bounds(world, e, diameter));
        zox_setv(effect, Rotation2, zox_getv(effect, Rotation2) + zox_delta_time * 1.6f);
    }
    zox_sys_on_end();
} zoxd_system(hold_particles_system);
