// tst: packed_quadtree, maps packed from a grid read back the same (fun/packed.c)
//  - seeded grids at each depth to 6: one value, areas, a value a column over a small range and the whole range
//  - every cell at every depth coarser and finer against the grid, its grid back, a clone after its first is remade
// tst: packed_quadtree_memory, what they hold: one value nothing, areas a few bytes, a value a column over a small
//  range less than its grid, the worst (every column its own) its grid's size and a bit a node over
//  - run: bash bsh/tst.sh packed_quadtree, packed_quadtree_memory
#define zox_tst_pqt_depth 6

// kind 0 one value, 1 quarters, 2 small range, 3 any byte
static void zox_tst_pqt_grid(byte* grid, byte depth, byte kind) {
    const int side = 1 << depth, half = side / 2;
    for (int i = 0; i < side * side; i++) {
        grid[i] = kind == 0 ? 200 : kind == 1 ? 250 + (i % side >= half) + (i / side >= half) * 2 :
            kind == 2 ? 100 + zox_tst_quad_rand() % 5 : zox_tst_quad_rand() % 256;
    }
}

void zox_tst_packed_quadtree_check(ecs* world) {
    (void) world;
    zox_tst_quad_seed = 666;
    PackedQuadtree tree = { 0 }, old = { 0 };
    zox_tst_check(!packed_quadtree_value(&tree, 3, (byte2) { 2, 5 }), "an unmade tree reads a value");
    int wrong = 0, wrong_back = 0, wrong_clone = 0;
    for (byte kind = 0; kind < 4; kind++)
    for (byte made = 0; made <= zox_tst_pqt_depth; made++) {
        const int side = 1 << made;
        byte grid[side * side], back[side * side];
        zox_tst_pqt_grid(grid, made, kind);
        const byte2 at = { 3, 6 };
        const byte before = packed_quadtree_value(&tree, 3, at);
        packed_quadtree_clone(&old, &tree);
        packed_quadtree_from_array(&tree, made, grid);
        wrong_clone += packed_quadtree_value(&old, 3, at) != before;
        packed_quadtree_to_array(&tree, made, back);
        wrong_back += memcmp(grid, back, side * side) != 0;
        for (byte depth = 0; depth <= zox_tst_pqt_depth; depth++)
        for (int i = 0; i < 1 << (depth * 2); i++) {
            const byte2 p = { i & ((1 << depth) - 1), i >> depth };
            const int x = depth > made ? p.x >> (depth - made) : p.x << (made - depth);
            const int y = depth > made ? p.y >> (depth - made) : p.y << (made - depth);
            wrong += packed_quadtree_value(&tree, depth, p) != grid[x + y * side];
        }
    }
    packed_quadtree_dispose(&tree);
    packed_quadtree_dispose(&old);
    zox_tst_check(!wrong, "[%i] cells read wrong", wrong);
    zox_tst_check(!wrong_back, "[%i] grids came back different", wrong_back);
    zox_tst_check(!wrong_clone, "[%i] clones changed with their tree", wrong_clone);
}

void zox_tst_packed_quadtree_memory_check(ecs* world) {
    (void) world;
    zox_tst_quad_seed = 666;
    PackedQuadtree tree = { 0 };
    int sizes[4];
    for (byte kind = 0; kind < 4; kind++) {
        byte grid[zox_tst_quad_cells];
        zox_tst_pqt_grid(grid, zox_tst_quad_depth, kind);
        packed_quadtree_from_array(&tree, zox_tst_quad_depth, grid);
        sizes[kind] = packed_quadtree_size(&tree);
    }
    packed_quadtree_dispose(&tree);
    zox_tst_check(sizeof(PackedQuadtree) == 16, "the component is [%i] bytes", (int) sizeof(PackedQuadtree));
    zox_tst_check(!sizes[0], "one value holds [%i] bytes", sizes[0]);
    // a bit for each of its 85 nodes that could split, 4 leaves of 2 bits
    zox_tst_check(sizes[1] == 11 + 1, "quarters hold [%i] bytes", sizes[1]);
    zox_tst_check(sizes[2] < zox_tst_quad_cells / 2, "a small range holds [%i] bytes", sizes[2]);
    zox_tst_check(sizes[3] <= zox_tst_quad_cells + 11, "any bytes hold [%i] bytes", sizes[3]);
}
