// tst: packed_quadtree_has and the two it's worked out with (fun/packed.c)
//  - depth reads what the tree was made at: its side is 1 << depth
//  - the splits' bytes: a bit for each node that could split, (4^d - 1) / 3 of them for a side of 1 << d, in bytes
//  - has: a position of a map finer than the tree is one of the tree's own cells' first corners, so it answers
//    from the side alone, never the values: a tree of one value and a tree with one place different (same side)
//    answer alike
//  - run: bash bsh/tst.sh packed_quadtree_has
void zox_tst_packed_quadtree_has_check(ecs* world) {
    (void) world;
    PackedQuadtree tree = { 0 };
    // depth: what it was made at
    byte grid8[64];
    memset(grid8, 0, sizeof(grid8));
    grid8[3 * 8 + 5] = 9;
    packed_quadtree_fill(&tree, 4, 200);
    zox_tst_check(packed_quadtree_depth(&tree) == 4,
        "a tree filled at depth 4 reads [%i], expected 4", (int) packed_quadtree_depth(&tree));
    packed_quadtree_from_array(&tree, 3, grid8);
    zox_tst_check(packed_quadtree_depth(&tree) == 3,
        "a tree made at depth 3 reads [%i], expected 3", (int) packed_quadtree_depth(&tree));
    // the splits' bytes: sides 1, 2, 4, 8, 16, 32, 64 (depths 0 to 6), (4^d - 1) / 3 bits rounded to bytes
    const int sides[] = { 1, 2, 4, 8, 16, 32, 64 };
    const int bytes[] = { 0, 1, 1, 3, 11, 43, 171 };
    for (int i = 0; i < 7; i++) {
        zox_tst_check(packed_quadtree_splits_size(sides[i]) == bytes[i],
            "a side of [%i] takes [%i] bytes for its splits, expected [%i]",
            sides[i], packed_quadtree_splits_size(sides[i]), bytes[i]);
    }
    // has on side-16 trees: the map is finer than the tree only past depth 4, then a position is one of the
    // tree's own cells when both of its coords are multiples of 1 << (depth - 4); at depth 4 and below it's 0
    byte grid[256];
    memset(grid, 0, sizeof(grid));
    grid[1] = 9;    // one place different over the 16 x 16
    PackedQuadtree place = { 0 };
    packed_quadtree_fill(&tree, 4, 200);
    packed_quadtree_from_array(&place, 4, grid);
    int wrong = 0, wrong_place = 0;
    for (byte depth = 0; depth <= 6; depth++)
    for (int i = 0; i < 1 << (depth * 2); i++) {
        const byte2 p = { i & ((1 << depth) - 1), i >> depth };
        const int expected = depth > 4 && !((p.x | p.y) & ((1 << (depth - 4)) - 1));
        wrong += packed_quadtree_has(&tree, depth, p) != expected;
        wrong_place += packed_quadtree_has(&place, depth, p) != expected;
    }
    zox_tst_check(!wrong, "[%i] has answers wrong on the tree of one value", wrong);
    zox_tst_check(!wrong_place, "[%i] has answers wrong on the tree with one place different", wrong_place);
    packed_quadtree_dispose(&tree);
    packed_quadtree_dispose(&place);
}
