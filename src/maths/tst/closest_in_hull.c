// tst: closest_in_hull, float2_closest_in_hull: the closest point in the area a few points stretch over, pure logic
//  - none, one, two (a line), four (a square, in any order) and points on a line, each point a disc of a radius
//  - inside it's the point itself, outside the edge or corner nearest
//  - run: bash bsh/tst.sh closest_in_hull
static void zox_tst_closest_in_hull_check(ecs* world) {
    (void) world;
    const float2 square[4] = { { 0, 0 }, { 1, 1 }, { 1, 0 }, { 0, 1 } };
    const float2 line[3] = { { 0, 0 }, { 2, 0 }, { 1, 0 } };
    const struct { const float2* points; byte count; float radius; float2 p; float2 want; } cases[] = {
        { square, 0, 0, { 3, 4 }, { 3, 4 } },
        { square, 1, 0, { 3, 4 }, { 0, 0 } },
        { square, 1, 1, { 3, 4 }, { 0.6f, 0.8f } },
        { square, 1, 1, { 0.3f, 0.4f }, { 0.3f, 0.4f } },
        { line, 2, 0, { 0.5f, 3 }, { 0.5f, 0 } },
        { line, 3, 0, { 5, 3 }, { 2, 0 } },
        { line, 3, 0.5f, { 1, -2 }, { 1, -0.5f } },
        { square, 4, 0, { 0.3f, 0.9f }, { 0.3f, 0.9f } },
        { square, 4, 0, { 0.5f, -1 }, { 0.5f, 0 } },
        { square, 4, 0, { 2, 3 }, { 1, 1 } },
        { square, 4, 0.25f, { 2, 0.5f }, { 1.25f, 0.5f } },
    };
    for (byte i = 0; i < sizeof(cases) / sizeof(*cases); i++) {
        const float2 at = float2_closest_in_hull(cases[i].p, cases[i].points, cases[i].count, cases[i].radius);
        zox_tst_check(float2_distance(at, cases[i].want) < 1e-5f, "case [%i]: (%f %f), want (%f %f)", i, at.x, at.y, cases[i].want.x, cases[i].want.y);
    }
}

static void zox_tsts_closest_in_hull(void) {
    zox_tst_add("closest_in_hull", zox_tst_maths_ready, zox_tst_closest_in_hull_check, 10);
    zox_tst_set_manual("closest_in_hull");
    zox_tst_set_setup("closest_in_hull", NULL, 1);
}
