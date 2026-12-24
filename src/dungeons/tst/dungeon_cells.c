// tst: dungeon_cells, the grid a dungeon's rooms are laid on (fun/layout.c), no world
//  - a zone holds as many cells as fit, never none and never over dungeon_cells_max
//  - the grid is round its centre
//  - a corridor as wide as it is lies in a cell's middle, as far from both its sides
//  - rooms a corridor joins are joined both ways round, others aren't
//  - run: bash bsh/tst.sh dungeon_cells
static void zox_tst_dungeon_cells_check(ecs* world) {
    (void) world;
    const int2 cells = dungeon_grid_cells((byte2) { dungeon_cell * 2, dungeon_cell * 4 });
    zox_tst_check(int2_equals(cells, (int2) { 2, 4 }), "a zone of 2 by 4 cells gives [%i] by [%i]", cells.x, cells.y);
    const int2 held = dungeon_grid_cells((byte2) { 255, dungeon_cell / 2 });
    zox_tst_check(held.x == int_min(255 / dungeon_cell, dungeon_cells_max) && held.y == 1,
        "a zone 255 by half a cell gives [%i] by [%i] cells", held.x, held.y);
    const int2 center = { 48, -48 }, grid = { 5, 6 };
    const int2 origin = dungeon_grid_origin(center, grid);
    zox_tst_check(center.x - origin.x == origin.x + grid.x * dungeon_cell - center.x &&
        center.y - origin.y == origin.y + grid.y * dungeon_cell - center.y, "a 5 by 6 grid starts at [%i] by [%i], not round its centre",
        origin.x, origin.y);
    for (int start = -dungeon_cell; start <= dungeon_cell; start += dungeon_cell) {
        const int middle = dungeon_cell_middle(start);
        zox_tst_check(middle - start == start + dungeon_cell - (middle + dungeon_corridor_width),
            "a corridor in the cell at [%i] starts at [%i], not in its middle", start, middle);
    }
    const DungeonLayout l = { .corridors_count = 2, .corridor_from = { 0, 1 }, .corridor_to = { 1, 2 } };
    zox_tst_check(dungeon_joined(&l, 0, 1) && dungeon_joined(&l, 1, 0), "rooms 0 and 1 aren't joined both ways");
    zox_tst_check(!dungeon_joined(&l, 0, 2) && !dungeon_joined(&l, 2, 0), "rooms 0 and 2 are joined");
}
