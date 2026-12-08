void particle2d_emit_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const int rate = zox_getv(e, ParticleEmitRate);
        const float2 bounds = zox_getv(e, Bounds2D);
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
        const uint first_index = zox_getv(e, ParticleEmitIndex);
        zox_setv(e, ParticleEmitIndex, first_index + rate);
        for (int j = 0; j < rate; j++) {
            const uint index = first_index + j;
            const float angle = rotation + index * (2 * M_PI / 8);
            const float2 local = { cosf(angle) * bounds.x * 0.5f, sinf(angle) * bounds.y * 0.5f };
            const entity particle = zox_ins(world, particle_prefab);
            zox_set_parent_non_fragment(world, particle, e);
            zox_setv(particle, Position2, float2_add(origin, local));
            zox_setv(particle, Velocity2D, ((float2) {
                cosf(angle) * bounds.x * 0.65f - sinf(angle) * bounds.y,
                sinf(angle) * bounds.y * 0.65f + cosf(angle) * bounds.x
            }));
            zox_setv(particle, Torque2D, 4);
            if (particle_size > 0) {
                zox_setv(particle, LayoutSize, int2_single(particle_size));
                zox_setv(particle, TextureSize, int2_single(particle_size));
            }
            zox_setv(particle, DestroyInTime, life);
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
