// tst: maths_planes, a plane from a float4 and a point's side of a plane (planes/fun.c, planes/frustum.c)
//  - plane_from_float4 { 1, 2, 3, 4 } gives the normal 1 2 3 and the distance 4
//  - is_outside_plane with the plane { { 0, 1, 0 }, 2 }: y 1 is not outside, y 3 is, y 2 is not
//  - run: bash bsh/tst.sh maths_planes
static void zox_tst_maths_planes_check(ecs* world) {
    (void) world;
    const plane p = plane_from_float4((float4) { 1, 2, 3, 4 });
    zox_tst_check(p.normal.x == 1 && p.normal.y == 2 && p.normal.z == 3,
        "plane_from_float4 gave the normal [%f %f %f], expected 1 2 3", p.normal.x, p.normal.y, p.normal.z);
    zox_tst_check(p.distance == 4, "plane_from_float4 gave the distance [%f], expected 4", p.distance);
    const plane up = { { 0, 1, 0 }, 2 };
    const byte at_1 = is_outside_plane(up, (float3) { 0, 1, 0 });
    const byte at_3 = is_outside_plane(up, (float3) { 0, 3, 0 });
    const byte at_2 = is_outside_plane(up, (float3) { 0, 2, 0 });
    zox_tst_check(!at_1, "is_outside_plane said y 1 is outside, [%i]", at_1);
    zox_tst_check(at_3, "is_outside_plane said y 3 is not outside, [%i]", at_3);
    zox_tst_check(!at_2, "is_outside_plane said y 2 is outside, [%i]", at_2);
}