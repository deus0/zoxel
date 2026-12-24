// tst: cave_reach, cave_segment_reaches (fun/geometry.c): the box it reaches, worked out by hand
//  - the box is blocks low (2 0 0) to high (3 0 0): world x 2..4, y 0..1, z 0..1
//  - a segment inside it: start (2.5 0.5 0.5) end (3.5 0.5 0.5) radius 0.5, its box is exactly x 2..4 y 0..1 z 0..1: reached
//  - one passing beside it within its radius: the line at y 2.5 is 1.5 above the box top y 1, radius 2 covers it: reached
//  - one passing beside it beyond its radius: the same line, radius 1 leaves 0.5 of gap: not reached
//  - one ending before the box: end x -1.5 with radius 0.5 stops at x -1, 3 short of the box at x 2: not reached
//  - run: bash bsh/tst.sh cave_reach

static byte zox_tst_cave_reach_ready(ecs* world) {
    return 1;
}

static void zox_tst_cave_reach_check(ecs* world) {
    const int3 low = { 2, 0, 0 }, high = { 3, 0, 0 };
    // inside: its low and high corners land on the box's own bounds, x 2..4 y 0..1 z 0..1
    const CaveSegment inside = { { 2.5f, 0.5f, 0.5f }, { 3.5f, 0.5f, 0.5f }, 0.5f };
    const byte r_inside = cave_segment_reaches(&inside, low, high);
    zox_tst_check(r_inside, "a segment inside the box reaches [%i]", r_inside);
    // within its radius: the line at y 2.5 is 1.5 from the box top y 1, radius 2 covers the 1.5
    const CaveSegment within = { { 2.5f, 2.5f, 0.5f }, { 3.5f, 2.5f, 0.5f }, 2.0f };
    const byte r_within = cave_segment_reaches(&within, low, high);
    zox_tst_check(r_within, "a segment 1.5 from the box top with radius 2 reaches [%i]", r_within);
    // beyond its radius: the same line, radius 1 leaves 0.5 of gap under the box
    const CaveSegment beyond = { { 2.5f, 2.5f, 0.5f }, { 3.5f, 2.5f, 0.5f }, 1.0f };
    const byte r_beyond = cave_segment_reaches(&beyond, low, high);
    zox_tst_check(!r_beyond, "a segment 1.5 from the box top with radius 1 does not reach [%i]", r_beyond);
    // ending before the box: its end at x -1.5 with radius 0.5 reaches x -1, 3 short of the box at x 2
    const CaveSegment ends = { { -4.5f, 0.5f, 0.5f }, { -1.5f, 0.5f, 0.5f }, 0.5f };
    const byte r_ends = cave_segment_reaches(&ends, low, high);
    zox_tst_check(!r_ends, "a segment ending at x -1.5 with radius 0.5 does not reach [%i]", r_ends);
    zox_log("[tst] [metric] cave_reach reaches: inside [%i] within radius [%i] beyond radius [%i] ending before [%i]",
        r_inside, r_within, r_beyond, r_ends);
}
