void hold_particles_start_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_has(e, HoldEffectLink) && zox_valid(zox_getv(e, HoldEffectLink))) {
            continue;
        }
        const entity effect = spawn_particle2D_emitter(world, e, 2, float2_single(8 * ui_scale),
            (color) { 64, 240, 220, 255 }, ui_hold_click_delay, prefab_hold_particle2);
        zox_setv(e, HoldEffectLink, effect);
    }
}
