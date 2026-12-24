// tst: collider_edge, the closest point of a point to an edge (colliders3/fun/closest.c)
//  - a point between the ends lands on the edge, past an end it clamps to that end
//  - an edge with no length gives its point for any point
//  - run: bash bsh/tst.sh collider_edge
static byte zox_tst_collider_edge_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_collider_edge_check(ecs* world) {
    (void) world;
    const float3 a = { 0, 0, 0 }, b = { 10, 0, 0 };
    const float3 mid = collider_closest_on_edge((float3) { 5, 3, 0 }, a, b);
    const float3 before = collider_closest_on_edge((float3) { -4, 1, 0 }, a, b);
    const float3 past = collider_closest_on_edge((float3) { 20, 0, 2 }, a, b);
    zox_tst_check(fabsf(mid.x - 5) < 0.0001f && fabsf(mid.y) < 0.0001f && fabsf(mid.z) < 0.0001f,
        "point 5 3 0 gave [%f %f %f], not 5 0 0", mid.x, mid.y, mid.z);
    zox_tst_check(fabsf(before.x) < 0.0001f && fabsf(before.y) < 0.0001f && fabsf(before.z) < 0.0001f,
        "point -4 1 0 gave [%f %f %f], not the start 0 0 0", before.x, before.y, before.z);
    zox_tst_check(fabsf(past.x - 10) < 0.0001f && fabsf(past.y) < 0.0001f && fabsf(past.z) < 0.0001f,
        "point 20 0 2 gave [%f %f %f], not the end 10 0 0", past.x, past.y, past.z);
    const float3 ends = { 2, 2, 2 };
    const float3 points[] = { { 9, 9, 9 }, { -3, 0, 2 }, { 2, 2, 2 } };
    int wrong = 0;
    for (int i = 0; i < 3; i++) {
        const float3 p = collider_closest_on_edge(points[i], ends, ends);
        wrong += fabsf(p.x - 2) > 0.0001f || fabsf(p.y - 2) > 0.0001f || fabsf(p.z - 2) > 0.0001f;
    }
    zox_tst_check(wrong == 0, "an edge with no length gave [%i] of 3 points the wrong point", wrong);
}
