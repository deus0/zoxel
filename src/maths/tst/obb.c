// tst: maths_obb, oriented boxes (bounds/obb.c): two half size 1 boxes touch by their middle distance
//  - not turned, 1.5 apart in x they touch: depth 0.5, normal along x; 2.5 apart they are apart
//  - turned 45 degrees about y it reaches 1.414 along x, so at 2.2 apart in x it still touches
//  - run: bash bsh/tst.sh maths_obb
static void zox_tst_maths_obb_check(ecs* world) {
    (void) world;
    const float3 half = { 1, 1, 1 };
    const obb a = obb_aligned((float3) { 1.5f, 0, 0 }, half);
    const obb b = obb_aligned(float3_zero, half);
    float3 normal;
    float depth;
    zox_tst_check(obb_contact(&a, &b, &normal, &depth) == 1, "boxes 1.5 apart in x didn't touch");
    zox_tst_check(fabsf(depth - 0.5f) < 0.001f, "boxes 1.5 apart in x have depth [%f], expected 0.5", depth);
    zox_tst_check(fabsf(normal.x) > 0.99f && fabsf(normal.y) < 0.001f && fabsf(normal.z) < 0.001f,
        "the normal is [%f %f %f], expected along x", normal.x, normal.y, normal.z);
    const obb c = obb_aligned((float3) { 2.5f, 0, 0 }, half);
    zox_tst_check(obb_contact(&c, &b, &normal, &depth) == 0, "boxes 2.5 apart in x touched");
    const float4 q = quaternion_from_axis_angle((float3) { 0, 1, 0 }, (float) M_PI / 4);
    const obb turned = obb_new(float3_zero, q, half);
    zox_tst_check(fabsf(obb_reach(&turned, (float3) { 1, 0, 0 }) - 1.414f) < 0.001f,
        "a box turned 45 degrees reaches [%f] along x, expected 1.414", obb_reach(&turned, (float3) { 1, 0, 0 }));
    const obb d = obb_aligned((float3) { 2.2f, 0, 0 }, half);
    zox_tst_check(obb_contact(&d, &turned, &normal, &depth) == 1, "a turned box 2.2 apart in x didn't touch");
}
