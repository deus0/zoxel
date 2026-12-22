// tst: tunk_map_read, a tunk's map made from a grid at each lod reads the same whatever depth asks
//  - at its own depth its grid back, coarser its cell's corner, finer the cell it's in; an empty one 0
//  - copied and made again at another lod, it's the new grid, the copy its old
//  - seeded grids: one value, a few areas (biomes, towns), a value a column (heights)
//  - run: bash bsh/tst.sh tunk_map_read
#define zox_tst_tmr_depth 4

static inline byte zox_tst_tmr_value(uint* rng, byte kind, int x, int y, int half) {
    return kind == 0 ? 7 : kind == 1 ? 3 + (x >= half) * 2 + (y >= half) : (byte) seed_next(rng);
}

byte zox_tst_tunk_map_read_ready(ecs* world) {
    (void) world;
    return 1;
}

void zox_tst_tunk_map_read_check(ecs* world) {
    (void) world;
    uint rng = seed_stream(666, 1);
    HeightMap map = { 0 };
    zox_tst_check(!made_HeightMap(&map, 0) && !getv_HeightMap(&map, 2, (byte2) { 1, 3 }), "an empty map is made, or reads a value");
    int wrong = 0, wrong_back = 0, wrong_copy = 0;
    for (byte kind = 0; kind < 3; kind++)
    for (byte lod = 0; lod <= zox_tst_tmr_depth; lod++) {
        const int side = 1 << lod;
        byte grid[side * side], back[side * side];
        for (int i = 0; i < side * side; i++) {
            grid[i] = zox_tst_tmr_value(&rng, kind, i % side, i / side, side / 2);
        }
        HeightMap old = { 0 };
        clone_HeightMap(&old, &map);
        const byte before = getv_HeightMap(&map, 3, (byte2) { 5, 2 });
        from_array_HeightMap(&map, lod, grid);
        wrong_copy += getv_HeightMap(&old, 3, (byte2) { 5, 2 }) != before;
        dispose_HeightMap(&old);
        to_array_HeightMap(&map, lod, back);
        wrong_back += !made_HeightMap(&map, lod) || memcmp(grid, back, side * side);
        for (byte depth = 0; depth <= zox_tst_tmr_depth; depth++)
        for (int i = 0; i < 1 << (depth * 2); i++) {
            const byte2 p = { i & ((1 << depth) - 1), i >> depth };
            const int x = depth > lod ? p.x >> (depth - lod) : p.x << (lod - depth);
            const int y = depth > lod ? p.y >> (depth - lod) : p.y << (lod - depth);
            wrong += getv_HeightMap(&map, depth, p) != grid[x + y * side];
        }
    }
    dispose_HeightMap(&map);
    zox_tst_check(!wrong, "[%i] columns read wrong", wrong);
    zox_tst_check(!wrong_back, "[%i] grids came back different", wrong_back);
    zox_tst_check(!wrong_copy, "[%i] copies changed with their map", wrong_copy);
}
