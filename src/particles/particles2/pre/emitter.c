entity spawn_prefab_particle2_emitter(ecs* world) {
    zox_prefab();
    zox_prefab_name("particle2D_emitter");
    zox_add(e, Particle2DEmitter);
    zox_add(e, DisableParentTransform);
    zox_setv(e, Position2, float2_zero);
    zox_setv(e, Rotation2, 0);
    zox_setv(e, ParticleRing, float2_zero);
    zox_setv(e, Color, color_white);
    zox_setv(e, Brightness, 1);
    zox_setv(e, ParticleEmitRate, 0);
    zox_setv(e, ParticleEmitIndex, 0);
    zox_setv(e, ParticleSize, 0);
    zox_setv(e, ParticleLife, 0.5f);
    return e;
}

entity spawn_particle2D_emitter(ecs* world, entity parent, int rate, float2 bounds, color tint, float life, entity particle_prefab) {
    const entity e = zox_ins(world, prefab_particle2_emitter);
    zox_set_unique_name(e, "particle2D_emitter");
    zox_setv(e, ParticleEmitRate, rate);
    zox_setv(e, ParticleRing, bounds);
    zox_setv(e, Color, tint);
    zox_setv(e, ParticleLife, life);
    if (zox_valid(particle_prefab)) {
        zox_link(world, e, ParticlePrefabLink, particle_prefab);
    }
    if (zox_valid(parent)) {
        if (zox_has(parent, Position2)) {
            zox_setv(e, Position2, zox_getv(parent, Position2));
        }
        zox_set_parent_non_fragment(world, e, parent);
    }
    return e;
}
