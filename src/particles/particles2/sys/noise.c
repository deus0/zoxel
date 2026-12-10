void particle2d_noise_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    init_delta_time();
    zox_sys_begin();
    zox_sys_out(ParticleNoiseDrift);
    zox_sys_out(Position2);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(ParticleNoiseDrift, drift);
        zox_sys_o(Position2, position);
        const entity parent = zox_get_parent(world, e);
        if (zox_valid(parent) && zox_has(parent, ParticleWaveNoise)) {
            drift->value = zox_getv(parent, ParticleWaveNoise);
        }
        // Neighbours sample the same moving field, keeping the rim coherent as it expands.
        const double x = 1024 + position->value.x * 36 + zox_current_time * 1.8;
        const double y = 1024 + position->value.y * 36;
        const float step = drift->value * delta_time;
        position->value.x += step * (4 * perlin_octaves(x, y, 1, 73, 1) - 1);
        position->value.y += step * (4 * perlin_octaves(x, y + 19.5, 1, 157, 1) - 1);
    }
    zox_sys_on_end();
} zoxd_system(particle2d_noise_system);
