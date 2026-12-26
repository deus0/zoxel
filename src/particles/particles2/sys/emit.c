void particle2d_emit_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        int rate = zox_getv(e, ParticleEmitRate);
        if (rate <= 0) {
            continue;
        }
        const uint first_index = zox_getv(e, ParticleEmitIndex);
        const int wave_size = rate;
        const float interval = zox_has(e, ParticleWaveInterval) ? zox_getv(e, ParticleWaveInterval) : 0;
        if (interval > 0) {
            const uint limit = zox_has(e, ParticleEmitLimit) ? zox_getv(e, ParticleEmitLimit) : 0;
            if (limit && first_index >= limit) {
                continue;
            }
            if (first_index && zox_current_time - zox_getv(e, AnimationStart) < interval) {
                continue;
            }
            zox_setv(e, AnimationStart, zox_current_time);
            if (limit && limit - first_index < (uint) rate) {
                rate = limit - first_index;
            }
        }
        const float noise = zox_has(e, ParticleWaveNoise) ? zox_getv(e, ParticleWaveNoise) : 0;
        const float2 bounds = zox_getv(e, ParticleRing);
        const float2 origin = zox_getv(e, Position2);
        const color tint = zox_getv(e, Color);
        const float brightness = zox_getv(e, Brightness);
        const float life = zox_getv(e, ParticleLife);
        const float rotation = zox_getv(e, Rotation2);
        const int particle_size = zox_getv(e, ParticleSize);
        entity particle_prefab = zox_get_link(world, e, ParticlePrefabLink);
        if (!zox_valid(particle_prefab)) {
            particle_prefab = prefab_particle2;
        }
        zox_setv(e, ParticleEmitIndex, first_index + rate);
        for (int j = 0; j < rate; j++) {
            const uint index = first_index + j;
            const float angle = interval > 0
                ? rotation + (j + (first_index / wave_size % 2) * 0.5f) * (2 * M_PI / wave_size)
                : rotation + index * (2 * M_PI / 8);
            const float2 outward = { cosf(angle), sinf(angle) };
            const float2 local = { outward.x * bounds.x * 0.5f, outward.y * bounds.y * 0.5f };
            const entity particle = zox_ins(world, particle_prefab);
            zox_set_parent_non_fragment(world, particle, e);
            zox_setv(particle, Position2, float2_add(origin, local));
            float particle_life = life;
            if (interval > 0) {
                particle_life *= randf_range(0.62f, 1.0f);
                if (noise > 0) {
                    zox_setv(particle, ParticleNoiseDrift, noise);
                }
                zox_setv(particle, Velocity2D, float2_multiply_float(local, 10));
                zox_add(particle, Frictioned);
                zox_setv(particle, Alpha, 1);
                zox_setv(particle, AnimationStart, zox_current_time);
                zox_setv(particle, FadeOutTime, particle_life);
            } else {
                zox_setv(particle, Velocity2D, ((float2) {
                    outward.x * bounds.x * 0.65f - outward.y * bounds.y,
                    outward.y * bounds.y * 0.65f + outward.x * bounds.x
                }));
                zox_setv(particle, Torque2D, 4);
            }
            if (particle_size > 0) {
                zox_setv(particle, LayoutSize, int2_single(particle_size));
                zox_setv(particle, TextureSize, int2_single(particle_size));
            }
            zox_setv(particle, DestroyInTime, particle_life);
            zox_setv(particle, Color, tint);
            zox_setv(particle, FillColor, tint);
            zox_setv(particle, OutlineColor, ((color) {
                int_min(tint.r + 64, 255), int_min(tint.g + 64, 255), int_min(tint.b + 64, 255), tint.a
            }));
            zox_setv(particle, Brightness, brightness);
        }
    }
    zox_sys_on_end();
} zoxd_system(particle2d_emit_system);
