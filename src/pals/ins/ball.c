// one half of a ball: its kind's model, drawn the ball's size
static entity spawn_zoxball_half(ecs* world, entity ball, entity model, float3 position) {
    const entity mesh = zox_valid(model) ? get_max_model_mesh(world, model) : 0;
    const entity e = zox_valid(mesh) ? spawn_mesh3_clone(world, mesh) : 0;
    if (!e) {
        return 0;
    }
    const entity vox = get_model_first(world, model);   // the kind's model is a group, its size its vox's
    const float across = zox_getv(vox, ChunkSize).x * zox_getv(vox, BlockScale) * zoxball_model_size / 32.0f;
    zox_add(e, VoxMesh);
    zox_set_unique_name(e, "zoxball_half");
    zox_setv(e, Position3D, position);
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, Scale1, 1);
    zox_setv(e, LocalPosition3D, float3_zero);
    zox_setv(e, LocalRotation3D, quaternion_identity);
    zox_setv(e, LocalScale1, across > 0 ? 2 * zoxball_radius / across : 1);
    zox_set_parent(world, e, ball);
    return e;
}

// a ball of a kind (a realm's item) at its user's hand, in no stage yet
entity spawn_zoxball_of(ecs* world, entity kind, entity user, float3 position) {
    zox_instance(prefab_zoxball);
    zox_name("zoxball");
    zox_setv(e, Position3D, position);
    zox_setv(e, Rotation3D, zoxball_upright(float4_rotate_float3(zox_getv(user, Rotation3D), (float3) { 0, 0, 1 })));
    zox_setv(e, Color, zox_getv(kind, Color));
    zox_setv(e, ZoxballPower, zox_getv(kind, ZoxballPower));
    zox_link(world, e, ProjectileUser, user);
    zox_link(world, e, ProjectileSkill, kind);
    const entity terrain = zox_get_link(world, user, TerrainLink);
    if (zox_valid(terrain)) {
        zox_link(world, e, ClockLink, terrain);
    }
    const entity lid = spawn_zoxball_half(world, e, zox_get_link(world, kind, ZoxballLidModel), position);
    const entity base = spawn_zoxball_half(world, e, zox_get_link(world, kind, ZoxballBaseModel), position);
    if (lid && base) {
        zox_link(world, e, ZoxballLid, lid);
        zox_link(world, e, ZoxballBase, base);
    }
    return e;
}

// a ball off a stack (a zoxball item) in its thrower's hand, still the stack's till it's thrown
entity spawn_zoxball(ecs* world, entity stack, entity user, float3 position) {
    const entity e = spawn_zoxball_of(world, zox_get_prefab(world, stack), user, position);
    zox_add(e, ZoxballInHand);
    zox_link(world, e, ZoxballStack, stack);
    return e;
}
