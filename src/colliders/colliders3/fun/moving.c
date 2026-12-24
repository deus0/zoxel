// a moving solid (DynamicCollider: a swung door) as others meet it now: its box, turned, its middle its ColliderOffset off
//  its place. 0 when it meets nothing: let through (CollisionDisabled), disabled, a prefab, or without a box
static inline byte collider_moving_box(ecs* world, entity e, obb* box) {
    if (zox_is_prefab(e) || zox_has(e, Disabled) || (zox_has(e, CollisionDisabled) && zox_getv(e, CollisionDisabled)) ||
        !zox_has(e, Position3D) || !zox_has(e, Bounds3D) || !zox_has(e, Rotation3D)) {
        return 0;
    }
    const float4 turn = zox_getv(e, Rotation3D);
    const float3 off = zox_has(e, ColliderOffset) ? float4_rotate_float3(turn, zox_getv(e, ColliderOffset)) : float3_zero;
    *box = obb_new(float3_add(zox_getv(e, Position3D), off), turn, zox_getv(e, Bounds3D));
    return 1;
}
