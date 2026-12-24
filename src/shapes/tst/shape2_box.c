// tst: shape2_box, shape2_box_depth's distance from a box's sides over the box 0 0 to 10 10
//  - corner 0: its edge pixels 0, its middle 4, outside negative
//  - corner 3: its corner pixel outside, its depth also its distance from its corners
//  - mirrored: (x, y) and (9 - x, y) agree for all 100 cells
//  - run: bash bsh/tst.sh shape2_box
static void zox_tst_shape2_box_check(ecs* world) {
    (void) world;
    zox_tst_check(shape2_box_depth(0, 0, 0, 0, 10, 10, 0) == 0 && shape2_box_depth(5, 5, 0, 0, 10, 10, 0) == 4 &&
        shape2_box_depth(3, 5, 0, 0, 10, 10, 0) == 3, "a box's depths with corner 0 are wrong");
    zox_tst_check(shape2_box_depth(-1, 5, 0, 0, 10, 10, 0) == -1 && shape2_box_depth(10, 5, 0, 0, 10, 10, 0) == -1,
        "outside the box is [%i] and [%i], not -1", shape2_box_depth(-1, 5, 0, 0, 10, 10, 0),
        shape2_box_depth(10, 5, 0, 0, 10, 10, 0));
    zox_tst_check(shape2_box_depth(0, 0, 0, 0, 10, 10, 3) == -3 && shape2_box_depth(3, 0, 0, 0, 10, 10, 3) == 0 &&
        shape2_box_depth(5, 5, 0, 0, 10, 10, 3) == 4, "cut corners' depths are wrong");
    int mirrored = 0;
    for (int x = 0; x < 10; x++) {
        for (int y = 0; y < 10; y++) {
            mirrored += shape2_box_depth(x, y, 0, 0, 10, 10, 0) != shape2_box_depth(9 - x, y, 0, 0, 10, 10, 0);
            mirrored += shape2_box_depth(x, y, 0, 0, 10, 10, 3) != shape2_box_depth(9 - x, y, 0, 0, 10, 10, 3);
        }
    }
    zox_tst_check(!mirrored, "[%i] of 200 cells broke the mirror", mirrored);
}
