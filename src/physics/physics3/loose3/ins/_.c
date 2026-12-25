// an entity made a loose body: a box this half its size, its middle at a place
void loose_body_add(ecs* world, entity e, float3 at, float3 half, float mass) {
    zox_setv(e, Position3D, at);
    zox_setv(e, Rotation3D, quaternion_identity);
    zox_setv(e, Bounds3D, half);
    zox_setv(e, Velocity3D, float3_zero);
    zox_setv(e, Acceleration3D, float3_zero);
    zox_setv(e, Omega3D, float3_zero);
    zox_setv(e, Alpha3D, float3_zero);
    zox_setv(e, Gravity3D, zox_default_gravity);
    zox_setv(e, Grounded, 0);
    zox_setv(e, GroundNormal, float3_zero);
    zox_setv(e, Mass, mass);
    zox_add(e, Frictioned);
    zox_add(e, LooseNear3D);
    zox_add(e, Loose3D);
}
