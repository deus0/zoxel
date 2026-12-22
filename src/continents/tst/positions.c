// tst: continent_positions, a region's continent and its cell in it, the first continent round the world's middle
//  - run: bash bsh/tst.sh continent_positions
byte zox_tst_continent_positions_ready(ecs* world) {
    (void) world;
    const int n = continent_dividor, half = n / 2;
    const int regions[] = { 0, half - 1, half, -half, -half - 1, -half - n - 1 };
    const int continents[] = { 0, 0, 1, 0, -1, -2 };
    const int cells[] = { half, n - 1, 0, 0, n - 1, n - 1 };
    for (byte i = 0; i < 6; i++) {
        const int2 region = { regions[i], regions[5 - i] };
        const int2 continent = region_position_to_continent_position(region);
        const int2 cell = region_position_to_continent_cell(region);
        zox_tst_check(int2_equals(continent, (int2) { continents[i], continents[5 - i] }),
            "region [%ix%i] is in continent [%ix%i]", region.x, region.y, continent.x, continent.y);
        zox_tst_check(int2_equals(cell, (int2) { cells[i], cells[5 - i] }),
            "region [%ix%i] is cell [%ix%i] of its continent", region.x, region.y, cell.x, cell.y);
    }
    return 1;
}
