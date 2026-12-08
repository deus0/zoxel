void hold_particles_start_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_has(e, HoldEffectLink) && zox_valid(zox_getv(e, HoldEffectLink))) {
            continue;
        }
        const entity canvas = zox_get_parent_by_id(world, e, zox_id(Canvas));
        const entity effect = spawn_particle2D_emitter(world, canvas, 2, float2_zero,
            (color) { 64, 240, 220, 255 }, hold_particle_life, prefab_hold_particle2);
        const float screen_size = hold_particles_screen_size(world, e);
        zox_setv(effect, Position2, hold_particles_position(world, zox_getv(e, Clicker), e));
        zox_setv(effect, Bounds2D, hold_particles_bounds(world, e, screen_size * hold_particle_start_ratio));
        zox_setv(effect, ParticleSize, int_max(4 * ui_scale, (int) roundf(screen_size * hold_particle_width_ratio)));
        zox_setv(e, HoldEffectLink, effect);
    }
}
