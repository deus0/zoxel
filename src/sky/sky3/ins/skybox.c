entity spawn_skybox(ecs* world, entity owner, entity shader) {
    // Keep the cube inside XR's short projection while covering the ordinary view.
    const float size = zox_xr_active ? 80 : 666;
    zox_instance(prefab_skybox);
    zox_set_parent(world, e, owner);
    zox_setv(e, Scale1, size);
    zox_setv(e, LocalScale1, size);
    if (shader) {
        zox_link(world, e, ShaderLink, shader);
        zox_add(e, MaterialRequest);
    }
    return e;
}
