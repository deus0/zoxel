// tst: maths_closest_point, find_closest_point (fun/closest_point.c) picks the point nearest a target
//  - no points (NULL, 0) gives zero, one point gives it whatever the target
//  - five points in a row, x 0 to 40: a target at 22 gives 20, at -5 gives 0, at 100 gives 40
//  - of two points as far away, the first is kept
//  - 300 points, the last the closest: found (a byte counting them never got past 255)
//  - run: bash bsh/tst.sh maths_closest_point
static void zox_tst_maths_closest_point_check(ecs* world) {
    (void) world;
    const int3 none = find_closest_point(NULL, 0, (int3) { 22, 0, 0 });
    zox_tst_check(none.x == 0 && none.y == 0 && none.z == 0, "no points gave [%i %i %i], not zero", none.x, none.y, none.z);
    const int3 one_point = { 7, -2, 3 };
    const int3 one = find_closest_point(&one_point, 1, (int3) { 100, 100, 100 });
    zox_tst_check(one.x == 7 && one.y == -2 && one.z == 3, "one point gave [%i %i %i], not itself", one.x, one.y, one.z);
    const int3 points[5] = {
        (int3) { 0, 0, 0 }, (int3) { 10, 0, 0 }, (int3) { 20, 0, 0 },
        (int3) { 30, 0, 0 }, (int3) { 40, 0, 0 },
    };
    const int3 at22 = find_closest_point(points, 5, (int3) { 22, 0, 0 });
    zox_tst_check(at22.x == 20 && at22.y == 0 && at22.z == 0, "a target at x 22 gave x [%i], not 20", at22.x);
    const int3 before = find_closest_point(points, 5, (int3) { -5, 0, 0 });
    zox_tst_check(before.x == 0, "a target at x -5 gave x [%i], not 0", before.x);
    const int3 beyond = find_closest_point(points, 5, (int3) { 100, 0, 0 });
    zox_tst_check(beyond.x == 40, "a target at x 100 gave x [%i], not 40", beyond.x);
    // of two points as far away, the first is kept
    const int3 pair[2] = { (int3) { 0, 0, 0 }, (int3) { 10, 0, 0 } };
    const int3 first = find_closest_point(pair, 2, (int3) { 5, 0, 0 });
    zox_tst_check(first.x == 0, "a tie kept [%i], not the first point", first.x);
    int3 many[300];
    for (int i = 0; i < 300; i++) {
        many[i] = (int3) { i, 0, 0 };
    }
    const int3 last = find_closest_point(many, 300, (int3) { 400, 0, 0 });
    zox_tst_check(last.x == 299, "of 300 points the last is closest, got [%i]", last.x);
}
