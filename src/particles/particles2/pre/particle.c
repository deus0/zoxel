entity spawn_prefab_particle2(ecs* world) {
    zox_prefab();
    // zox_prefab_name("particle2");
    zox_add(e, Particle);
    zox_add(e, Particle2D);
    zox_add(e, DisableParentTransform);
    zox_set(e, Position2, { float2_zero });
    zox_set(e, Rotation2, { 0 });
    zox_set(e, Scale1, { 1 });
    zox_set(e, Velocity2D, {{ 0, 0 }});
    zox_set(e, Acceleration2D, {{ 0, 0 }});
    zox_set(e, Torque2D, { 0 });
    zox_set(e, Brightness, { 1 });
    zox_set(e, DestroyInTime, { 0 });
    return e;
}

// a 2D particle drawn as a mesh, its Scale1 its size in the world; without one a particle is drawn by what its prefab
//  adds (a hold's is a ui element)
entity spawn_prefab_particle2_mesh(ecs* world, entity prefab, entity mesh) {
    zox_prefab_child(prefab);
    zox_setv(e, Color, color_white);
    zox_setv(e, Alpha, 1);
    zox_set_link(world, e, MeshLink, mesh);
    return e;
}
