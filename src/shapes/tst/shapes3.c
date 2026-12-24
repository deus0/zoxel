// tst: shape3_solids, shape3_primitive_contains answers inside and outside points per kind
//  - every kind holds { 0, 0, 0 } and none holds { 1.1, 0, 0 }
//  - ellipsoid and cylinder hold their named edge points and reject the others
//  - cone holds its base edge, rejects its narrow top and holds its apex
//  - run: bash bsh/tst.sh shape3_solids
static void zox_tst_shape3_solids_check(ecs* world) {
    (void) world;
    const byte kinds[] = { shape3_ellipsoid, shape3_cylinder, shape3_cone };
    int origin_holds = 0, outside_holds = 0;
    for (int i = 0; i < 3; i++) {
        origin_holds += shape3_primitive_contains(kinds[i], (float3) { 0, 0, 0 });
        outside_holds += shape3_primitive_contains(kinds[i], (float3) { 1.1f, 0, 0 });
    }
    zox_tst_check(origin_holds == 3, "[%i] of 3 kinds hold the origin, not all", origin_holds);
    zox_tst_check(outside_holds == 0, "[%i] of 3 kinds held a point outside the unit box", outside_holds);
    zox_tst_check(shape3_primitive_contains(shape3_ellipsoid, (float3) { 0.9f, 0, 0 }) &&
        !shape3_primitive_contains(shape3_ellipsoid, (float3) { 0.8f, 0.8f, 0 }),
        "the ellipsoid got its edge points wrong");
    zox_tst_check(shape3_primitive_contains(shape3_cylinder, (float3) { 0.9f, 0.9f, 0 }) &&
        !shape3_primitive_contains(shape3_cylinder, (float3) { 0.8f, 0, 0.8f }),
        "the cylinder got its edge points wrong");
    zox_tst_check(shape3_primitive_contains(shape3_cone, (float3) { 0.9f, -1, 0 }) &&
        !shape3_primitive_contains(shape3_cone, (float3) { 0.5f, 0.5f, 0 }) &&
        shape3_primitive_contains(shape3_cone, (float3) { 0, 1, 0 }),
        "the cone got its base, top or apex wrong");
}
