// tst: float3_axes, axis picks of float3_least_axis, float3_main_axis, float3_min and float3_max, pure logic
//  - float3_least_axis with the least on each axis: (1 2 3) is 0, (3 2 1) is 2, (2 1 3) is 1
//  - float3_least_axis with negatives: (-3 2 1) is 0, (2 -3 1) is 1, (2 1 -3) is 2
//  - float3_least_axis ties go to the first of equals: (2 1 1) is 1, (1 1 2) is 0, (1 1 1) is 0
//  - float3_main_axis is the axis with the biggest size either way along it: (1 2 3) is 2,
//    (3 2 1) is 0, (-3 2 1) is 0, (-1 -2 -3) is 2, tie (2 2 1) is 0
//  - float3_min and float3_max of (1 5 -2) and (4 -1 3): min (1 -1 -2), max (4 5 3)
//  - run: bash bsh/tst.sh float3_axes

static void zox_tst_float3_axes_check(ecs* world) {
    (void) world;
    // least_axis: the least on each axis
    zox_tst_check(float3_least_axis((float3) { 1, 2, 3 }) == 0,
        "float3_least_axis of (1 2 3) gave %i, want 0", float3_least_axis((float3) { 1, 2, 3 }));
    zox_tst_check(float3_least_axis((float3) { 3, 2, 1 }) == 2,
        "float3_least_axis of (3 2 1) gave %i, want 2", float3_least_axis((float3) { 3, 2, 1 }));
    zox_tst_check(float3_least_axis((float3) { 2, 1, 3 }) == 1,
        "float3_least_axis of (2 1 3) gave %i, want 1", float3_least_axis((float3) { 2, 1, 3 }));
    // least_axis with negatives
    zox_tst_check(float3_least_axis((float3) { -3, 2, 1 }) == 0,
        "float3_least_axis of (-3 2 1) gave %i, want 0", float3_least_axis((float3) { -3, 2, 1 }));
    zox_tst_check(float3_least_axis((float3) { 2, -3, 1 }) == 1,
        "float3_least_axis of (2 -3 1) gave %i, want 1", float3_least_axis((float3) { 2, -3, 1 }));
    zox_tst_check(float3_least_axis((float3) { 2, 1, -3 }) == 2,
        "float3_least_axis of (2 1 -3) gave %i, want 2", float3_least_axis((float3) { 2, 1, -3 }));
    // least_axis ties go to the first of equals: x, then y, then z
    zox_tst_check(float3_least_axis((float3) { 2, 1, 1 }) == 1,
        "float3_least_axis of (2 1 1) gave %i, want 1", float3_least_axis((float3) { 2, 1, 1 }));
    zox_tst_check(float3_least_axis((float3) { 1, 1, 2 }) == 0,
        "float3_least_axis of (1 1 2) gave %i, want 0", float3_least_axis((float3) { 1, 1, 2 }));
    zox_tst_check(float3_least_axis((float3) { 1, 1, 1 }) == 0,
        "float3_least_axis of (1 1 1) gave %i, want 0", float3_least_axis((float3) { 1, 1, 1 }));
    // main_axis: the axis with the biggest size, either way along it
    zox_tst_check(float3_main_axis((float3) { 1, 2, 3 }) == 2,
        "float3_main_axis of (1 2 3) gave %i, want 2", float3_main_axis((float3) { 1, 2, 3 }));
    zox_tst_check(float3_main_axis((float3) { 3, 2, 1 }) == 0,
        "float3_main_axis of (3 2 1) gave %i, want 0", float3_main_axis((float3) { 3, 2, 1 }));
    zox_tst_check(float3_main_axis((float3) { -3, 2, 1 }) == 0,
        "float3_main_axis of (-3 2 1) gave %i, want 0", float3_main_axis((float3) { -3, 2, 1 }));
    zox_tst_check(float3_main_axis((float3) { -1, -2, -3 }) == 2,
        "float3_main_axis of (-1 -2 -3) gave %i, want 2", float3_main_axis((float3) { -1, -2, -3 }));
    // main_axis tie: x and y share the biggest size, the first of equals wins
    zox_tst_check(float3_main_axis((float3) { 2, 2, 1 }) == 0,
        "float3_main_axis of (2 2 1) gave %i, want 0", float3_main_axis((float3) { 2, 2, 1 }));
    // min and max: each axis the smaller / larger
    const float3 a = { 1, 5, -2 };
    const float3 b = { 4, -1, 3 };
    const float3 lo = float3_min(a, b);
    zox_tst_check(lo.x == 1 && lo.y == -1 && lo.z == -2,
        "float3_min of (1 5 -2) (4 -1 3) gave (%f %f %f), want (1 -1 -2)", lo.x, lo.y, lo.z);
    const float3 hi = float3_max(a, b);
    zox_tst_check(hi.x == 4 && hi.y == 5 && hi.z == 3,
        "float3_max of (1 5 -2) (4 -1 3) gave (%f %f %f), want (4 5 3)", hi.x, hi.y, hi.z);
}

static void zox_tsts_float3_axes(void) {
    zox_tst_add("float3_axes", zox_tst_maths_ready, zox_tst_float3_axes_check, 30);
    zox_tst_set_setup("float3_axes", NULL, 1);
}
