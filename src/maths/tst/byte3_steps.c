// tst: byte3_steps, one step each way and the reverse wraps at a size 16 chunk's edges, pure logic
//  - byte3_left right down up back front one step from (5 6 7): left (4 6 7), right (6 6 7),
//    down (5 5 7), up (5 7 7), back (5 6 6), front (5 6 8)
//  - the six byte3_reverse_ ones wrapping at the edges of a size 16 chunk: left from x 0 gives 15,
//    right from x 15 gives 0, and the same for y and z
//  - byte3_in_bounds and byte3_on_edge at a corner (0 0 0), a face (0 8 8), the middle (8 8 8)
//    and just past the size (16 8 8): in bounds 1 1 1 0, on edge 1 1 0 0
//  - run: bash bsh/tst.sh byte3_steps

static void zox_tst_byte3_steps_check(ecs* world) {
    (void) world;
    const byte3 size = { 16, 16, 16 };
    // one step each way from (5 6 7)
    const byte3 p = { 5, 6, 7 };
    const byte3 left = byte3_left(p);
    zox_tst_check(left.x == 4 && left.y == 6 && left.z == 7,
        "byte3_left of (5 6 7) gave (%i %i %i), want (4 6 7)", left.x, left.y, left.z);
    const byte3 right = byte3_right(p);
    zox_tst_check(right.x == 6 && right.y == 6 && right.z == 7,
        "byte3_right of (5 6 7) gave (%i %i %i), want (6 6 7)", right.x, right.y, right.z);
    const byte3 down = byte3_down(p);
    zox_tst_check(down.x == 5 && down.y == 5 && down.z == 7,
        "byte3_down of (5 6 7) gave (%i %i %i), want (5 5 7)", down.x, down.y, down.z);
    const byte3 up = byte3_up(p);
    zox_tst_check(up.x == 5 && up.y == 7 && up.z == 7,
        "byte3_up of (5 6 7) gave (%i %i %i), want (5 7 7)", up.x, up.y, up.z);
    const byte3 back = byte3_back(p);
    zox_tst_check(back.x == 5 && back.y == 6 && back.z == 6,
        "byte3_back of (5 6 7) gave (%i %i %i), want (5 6 6)", back.x, back.y, back.z);
    const byte3 front = byte3_front(p);
    zox_tst_check(front.x == 5 && front.y == 6 && front.z == 8,
        "byte3_front of (5 6 7) gave (%i %i %i), want (5 6 8)", front.x, front.y, front.z);
    // the reverse ones wrap at the edges of a size 16 chunk
    const byte3 at_x0 = { 0, 5, 6 };
    const byte3 at_x15 = { 15, 5, 6 };
    const byte3 at_y0 = { 5, 0, 6 };
    const byte3 at_y15 = { 5, 15, 6 };
    const byte3 at_z0 = { 5, 6, 0 };
    const byte3 at_z15 = { 5, 6, 15 };
    const byte3 rl = byte3_reverse_left(at_x0, size);
    zox_tst_check(rl.x == 15 && rl.y == 5 && rl.z == 6,
        "byte3_reverse_left of (0 5 6) gave (%i %i %i), want (15 5 6)", rl.x, rl.y, rl.z);
    const byte3 rr = byte3_reverse_right(at_x15);
    zox_tst_check(rr.x == 0 && rr.y == 5 && rr.z == 6,
        "byte3_reverse_right of (15 5 6) gave (%i %i %i), want (0 5 6)", rr.x, rr.y, rr.z);
    const byte3 rd = byte3_reverse_down(at_y0, size);
    zox_tst_check(rd.x == 5 && rd.y == 15 && rd.z == 6,
        "byte3_reverse_down of (5 0 6) gave (%i %i %i), want (5 15 6)", rd.x, rd.y, rd.z);
    const byte3 ru = byte3_reverse_up(at_y15);
    zox_tst_check(ru.x == 5 && ru.y == 0 && ru.z == 6,
        "byte3_reverse_up of (5 15 6) gave (%i %i %i), want (5 0 6)", ru.x, ru.y, ru.z);
    const byte3 rb = byte3_reverse_back(at_z0, size);
    zox_tst_check(rb.x == 5 && rb.y == 6 && rb.z == 15,
        "byte3_reverse_back of (5 6 0) gave (%i %i %i), want (5 6 15)", rb.x, rb.y, rb.z);
    const byte3 rf = byte3_reverse_front(at_z15);
    zox_tst_check(rf.x == 5 && rf.y == 6 && rf.z == 0,
        "byte3_reverse_front of (5 6 15) gave (%i %i %i), want (5 6 0)", rf.x, rf.y, rf.z);
    // in bounds and on edge: corner, a face, the middle, just past the size
    const byte3 corner = { 0, 0, 0 };
    const byte3 face = { 0, 8, 8 };
    const byte3 middle = { 8, 8, 8 };
    const byte3 past = { 16, 8, 8 };
    zox_tst_check(byte3_in_bounds(corner, size) == 1,
        "byte3_in_bounds of (0 0 0) gave %i, want 1", byte3_in_bounds(corner, size));
    zox_tst_check(byte3_in_bounds(face, size) == 1,
        "byte3_in_bounds of (0 8 8) gave %i, want 1", byte3_in_bounds(face, size));
    zox_tst_check(byte3_in_bounds(middle, size) == 1,
        "byte3_in_bounds of (8 8 8) gave %i, want 1", byte3_in_bounds(middle, size));
    zox_tst_check(byte3_in_bounds(past, size) == 0,
        "byte3_in_bounds of (16 8 8) gave %i, want 0", byte3_in_bounds(past, size));
    zox_tst_check(byte3_on_edge(corner, size) == 1,
        "byte3_on_edge of (0 0 0) gave %i, want 1", byte3_on_edge(corner, size));
    zox_tst_check(byte3_on_edge(face, size) == 1,
        "byte3_on_edge of (0 8 8) gave %i, want 1", byte3_on_edge(face, size));
    zox_tst_check(byte3_on_edge(middle, size) == 0,
        "byte3_on_edge of (8 8 8) gave %i, want 0", byte3_on_edge(middle, size));
    zox_tst_check(byte3_on_edge(past, size) == 0,
        "byte3_on_edge of (16 8 8) gave %i, want 0", byte3_on_edge(past, size));
}

static void zox_tsts_byte3_steps(void) {
    zox_tst_add("byte3_steps", zox_tst_maths_ready, zox_tst_byte3_steps_check, 30);
    zox_tst_set_setup("byte3_steps", NULL, 1);
}
