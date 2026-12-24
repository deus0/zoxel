// tst: continent_blend, the bilinear read of a cell's 4 corners and the corner a column lies in
// - the four corners of the blend give that corner
// - the middle of the blend gives the average of the corners
// - continent_corner of a column in the middle of a region
// - continent_corner of a column on both sides of 0
//  - run: bash bsh/tst.sh continent_blend
byte zox_tst_continent_blend_ready(ecs* world) {
    (void) world;
    // continent_blend(a, b, c, d, across) = lerp(lerp(a, b, x), lerp(c, d, x), y),
    // lerp(p, q, t) = (1 - t) * p + t * q; with a, b, c, d = 10, 20, 30, 40:
    // across (0, 0): lerp(10, 20, 0) = 10, lerp(30, 40, 0) = 30, lerp(10, 30, 0) = 10, the corner a
    // across (1, 0): lerp(10, 20, 1) = 20, lerp(30, 40, 1) = 40, lerp(20, 40, 0) = 20, the corner b
    // across (0, 1): lerp(10, 20, 0) = 10, lerp(30, 40, 0) = 30, lerp(10, 30, 1) = 30, the corner c
    // across (1, 1): lerp(10, 20, 1) = 20, lerp(30, 40, 1) = 40, lerp(20, 40, 1) = 40, the corner d
    // across (0.5, 0.5): lerp(10, 20, 0.5) = 15, lerp(30, 40, 0.5) = 35, lerp(15, 35, 0.5) = 25,
    //   (10 + 20 + 30 + 40) / 4 = 100 / 4 = 25
    const float2 zero = { 0, 0 }, right = { 1, 0 }, up = { 0, 1 }, both = { 1, 1 }, half = { 0.5f, 0.5f };
    zox_tst_check(continent_blend(10, 20, 30, 40, zero) == 10, "the corner (0, 0) gives [%f]", continent_blend(10, 20, 30, 40, zero));
    zox_tst_check(continent_blend(10, 20, 30, 40, right) == 20, "the corner (1, 0) gives [%f]", continent_blend(10, 20, 30, 40, right));
    zox_tst_check(continent_blend(10, 20, 30, 40, up) == 30, "the corner (0, 1) gives [%f]", continent_blend(10, 20, 30, 40, up));
    zox_tst_check(continent_blend(10, 20, 30, 40, both) == 40, "the corner (1, 1) gives [%f]", continent_blend(10, 20, 30, 40, both));
    zox_tst_check(continent_blend(10, 20, 30, 40, half) == 25, "the middle gives [%f], (10 + 20 + 30 + 40) / 4", continent_blend(10, 20, 30, 40, half));
    // continent_corner(column, region_blocks, &across): at = column - region_blocks / 2,
    // first = floor_div(at, region_blocks), across = (at - first * region_blocks) / region_blocks
    // column (16, 16), region_blocks 16: at (8, 8), first (0, 0), across (8 / 16, 8 / 16) = (0.5, 0.5)
    // column (15, 15), region_blocks 32: at (-1, -1), first (-1, -1), across (31 / 32, 31 / 32), below 0
    // column (17, 17), region_blocks 32: at (1, 1), first (0, 0), across (1 / 32, 1 / 32), above 0
    float2 across;
    const int2 mid = continent_corner((int2) { 16, 16 }, 16, &across);
    zox_tst_check(int2_equals(mid, (int2) { 0, 0 }) && across.x == 0.5f && across.y == 0.5f,
        "the column (16, 16) of 16 blocks is in region [%ix%i] across [%f, %f]", mid.x, mid.y, across.x, across.y);
    const int2 below = continent_corner((int2) { 15, 15 }, 32, &across);
    zox_tst_check(int2_equals(below, (int2) { -1, -1 }) && across.x == 31.0f / 32 && across.y == 31.0f / 32,
        "the column (15, 15) of 32 blocks is in region [%ix%i] across [%f, %f]", below.x, below.y, across.x, across.y);
    const int2 above = continent_corner((int2) { 17, 17 }, 32, &across);
    zox_tst_check(int2_equals(above, (int2) { 0, 0 }) && across.x == 1.0f / 32 && across.y == 1.0f / 32,
        "the column (17, 17) of 32 blocks is in region [%ix%i] across [%f, %f]", above.x, above.y, across.x, across.y);
    return 1;
}
