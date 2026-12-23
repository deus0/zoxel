// tst: lake_bowls, a lake's maths alone (heights/fun/_.c), no world
//  - a lake by hand: its bowl deepest at its centre, never deeper further out, the same each way, none from its rim on
//  - a seed's cells: some with a lake, some without, each lake inside its own cell and the same from any of its columns;
//    another seed's are others
//  - run: bash bsh/tst.sh lake_bowls
static byte zox_tst_lake_bowls_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_lake_bowls_check(ecs* world) {
    (void) world;
    const TerrainLake lake = { .centre = { 100, 100 }, .radius = 10, .depth = 4 };
    int last = terrain_lake_dip(&lake, lake.centre);
    zox_tst_check(last == 4, "its centre is [%i] deep, not 4", last);
    for (int i = 1; i <= 11; i++) {
        const int dip = terrain_lake_dip(&lake, (int2) { 100 + i, 100 });
        zox_tst_check(dip <= last && (i < 10 || !dip), "[%i] from its centre it's [%i] deep, [%i] a block nearer", i, dip, last);
        zox_tst_check(dip == terrain_lake_dip(&lake, (int2) { 100 - i, 100 }) && dip == terrain_lake_dip(&lake, (int2) { 100, 100 + i }) &&
            dip == terrain_lake_dip(&lake, (int2) { 100, 100 - i }), "[%i] from its centre it isn't as deep each way", i);
        last = dip;
    }
    TerrainHeights heights = { .seed = 666 }, others = { .seed = 667 };
    const int cell = zox_lake_cell;
    int lakes = 0, outside = 0, unlike = 0, moved = 0;
    for (int y = -20; y < 20; y++) for (int x = -20; x < 20; x++) {
        const int2 low = { x * cell, y * cell }, high = { low.x + cell - 1, low.y + cell - 1 };
        TerrainLake a = { 0 }, b = { 0 }, other = { 0 };
        const byte has = terrain_lake_in_cell(&heights, low, &a);
        unlike += has != terrain_lake_in_cell(&heights, high, &b) || !int2_equals(a.centre, b.centre) || a.radius != b.radius || a.depth != b.depth;
        moved += has != terrain_lake_in_cell(&others, low, &other) || !int2_equals(a.centre, other.centre);
        lakes += has;
        outside += has && (a.centre.x - a.radius < low.x || a.centre.y - a.radius < low.y || a.centre.x + a.radius > high.x ||
            a.centre.y + a.radius > high.y);
    }
    zox_log("[tst] lake_bowls: [%i] lakes in 1600 cells, [%i] cells differ with another seed", lakes, moved);
    zox_tst_check(lakes > 0 && lakes < 1600, "[%i] of 1600 cells have a lake", lakes);
    zox_tst_check(!outside, "[%i] lakes reach out of their cell", outside);
    zox_tst_check(!unlike, "[%i] cells have another lake from another of their columns", unlike);
    zox_tst_check(moved, "another seed has the same lakes");
}
