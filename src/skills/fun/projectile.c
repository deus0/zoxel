// a projectile whose way crosses an open portal before `reach` metres along it: out of the other, going on as it was
//  - 0 without one in its way
byte projectile_portal(ecs* world, entity e, entity terrain, float3 from, float3 way, float reach) {
    quad3 in, out;
    const float along = portal_crossing(world, terrain, from, float3_add(from, float3_scale(way, reach)), &in, &out);
    if (along < 0) {
        return 0;
    }
    const float4 turn = quad3_turn(&in, &out);
    const float3 through = quad3_carry(&in, &out, float3_add(from, float3_scale(way, along * reach)));
    zox_setm(e, Position3D, float3_add(through, float3_scale(quad3_normal(&out), portal_surface_offset)));
    zox_setm(e, Rotation3D, quaternion_rotate(turn, zox_getv(e, Rotation3D)));
    zox_setm(e, Velocity3D, float4_rotate_float3(turn, zox_getv(e, Velocity3D)));
    return 1;
}
