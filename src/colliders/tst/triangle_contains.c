// tst: triangle_contains, whether a point is in a triangle (colliders3/fun/closest.c)
//  - the middle, each corner and each edge's middle are in, a point just past an edge is out
//  - the same triangle with its corners in the other order holds the same points
//  - run: bash bsh/tst.sh triangle_contains
static byte zox_tst_triangle_contains_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_triangle_contains_check(ecs* world) {
    (void) world;
    // by hand: the triangle (0 0 0), (1 0 0), (0 1 0) lies in z 0 with its normal +z,
    // so contains is 1 when x >= 0, y >= 0 and x + y <= 1, whatever z is
    const collider_triangle3 tri = collider_triangle3_new(float3_zero, (float3) { 1, 0, 0 }, (float3) { 0, 1, 0 });
    const collider_triangle3 flipped = collider_triangle3_new(float3_zero, (float3) { 0, 1, 0 }, (float3) { 1, 0, 0 });
    // the middle, the three corners and the three edge middles are in
    const float3 in[] = { { 1.0f / 3, 1.0f / 3, 0 }, { 0, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 },
        { 0.5f, 0, 0 }, { 0.5f, 0.5f, 0 }, { 0, 0.5f, 0 } };
    int wrong = 0;
    for (int i = 0; i < 7; i++) {
        wrong += !collider_triangle3_contains(tri, in[i]);
    }
    zox_tst_check(wrong == 0, "the middle, the corners or an edge's middle gave [%i] of 7 not in", wrong);
    // a point just past each edge is out: past ab at y 0, past bc at x + y 1, past ca at x 0
    const float3 out[] = { { 0.5f, -0.1f, 0 }, { 0.6f, 0.6f, 0 }, { -0.1f, 0.5f, 0 } };
    wrong = 0;
    for (int i = 0; i < 3; i++) {
        wrong += collider_triangle3_contains(tri, out[i]);
    }
    zox_tst_check(wrong == 0, "a point just past an edge gave [%i] of 3 in", wrong);
    // the same triangle with its corners in the other order holds the same points
    wrong = 0;
    for (int i = 0; i < 7; i++) {
        wrong += !collider_triangle3_contains(flipped, in[i]);
    }
    for (int i = 0; i < 3; i++) {
        wrong += collider_triangle3_contains(flipped, out[i]);
    }
    zox_tst_check(wrong == 0, "the flipped order gave [%i] of 10 points the wrong answer", wrong);
}
