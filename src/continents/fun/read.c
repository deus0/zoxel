// A cell of a continent's maps, by its region. Its continent not made yet, or not there (a road looking past where it
//  streams, a test with no terrain): planned from the seed, the same bytes
static inline entity continent_made(ecs* world, entity terrain, int2 position) {
    const entity continent = terrain ? int2_hashmap_get(zox_get(terrain, ContinentLinks)->value, position) : 0;
    // just spawned, its components come at the merge
    return zox_valid(continent) && zox_has(continent, LandMap) && !zox_has(continent, Generating) ? continent : 0;
}

// how high the land lies there, and how hard its plates close (continent_uplift_still neither way)
static inline byte2 continent_ground_read(ecs* world, entity terrain, lint world_seed, int2 region_position) {
    const int2 position = region_position_to_continent_position(region_position);
    const int2 cell = int2_sub(region_position, continent_first_region(position));
    const entity continent = continent_made(world, terrain, position);
    if (continent) {
        const byte2 at = { cell.x, cell.y };
        return (byte2) { getv_LandMap(zox_get(continent, LandMap), continent_map_depth, at),
            getv_UpliftMap(zox_get(continent, UpliftMap), continent_map_depth, at) };
    }
    ContinentPlate plates[continent_plates_near];
    const byte count = continent_plates_round(world_seed, position, plates);
    byte2 ground;
    continent_land_at(plates, count, (uint) world_seed, position, cell, &ground.x, &ground.y);
    return ground;
}

static inline byte continent_land_read(ecs* world, entity terrain, lint world_seed, int2 region_position) {
    return continent_ground_read(world, terrain, world_seed, region_position).x;
}

// its temperature and moisture
static inline byte2 continent_climate_read(ecs* world, entity terrain, lint world_seed, int2 region_position) {
    const int2 position = region_position_to_continent_position(region_position);
    const int2 cell = int2_sub(region_position, continent_first_region(position));
    const entity continent = continent_made(world, terrain, position);
    if (continent) {
        const byte2 at = { cell.x, cell.y };
        return (byte2) { getv_TemperatureMap(zox_get(continent, TemperatureMap), continent_map_depth, at),
            getv_HumidityMap(zox_get(continent, HumidityMap), continent_map_depth, at) };
    }
    ContinentPlate plates[continent_plates_near];
    const byte count = continent_plates_round(world_seed, position, plates);
    return continent_climate_plan(plates, count, (uint) world_seed, position, cell);
}

// the cells low to high of a continent that isn't made, into a square of regions `side` a row its cell 0, 0 is at `at` in
//  - the land each cell's rain comes over is its neighbours' too: planned once, not a cell's 39 at a time
static void continent_area_plan(lint world_seed, int2 position, int2 low, int2 high, int2 at, int side, byte2* grounds, byte2* climates) {
    ContinentPlate plates[continent_plates_near];
    const byte count = continent_plates_round(world_seed, position, plates);
    const int2 wind = continent_wind((uint) world_seed);
    int2 before = int2_zero, after = int2_zero;     // cells round them their rain comes over
    for (byte k = 0; k < 6 && climates; k++) {
        const int2 off = continent_wind_cell(wind, int2_zero, k / 2, k & 1 ? continent_rain_reach : 0);
        before = (int2) { int_min(before.x, off.x), int_min(before.y, off.y) };
        after = (int2) { int_max(after.x, off.x), int_max(after.y, off.y) };
    }
    const int2 from = int2_add(low, before), to = int2_add(high, after);
    const int across = to.x - from.x + 1, down = to.y - from.y + 1;
    byte2 lands[across * down];
    for (int i = 0; i < across * down; i++) {
        continent_land_at(plates, count, (uint) world_seed, position, (int2) { from.x + i % across, from.y + i / across }, &lands[i].x, &lands[i].y);
    }
    for (int y = low.y; y <= high.y; y++) for (int x = low.x; x <= high.x; x++) {
        const int into = at.x + x + (at.y + y) * side;
        grounds[into] = lands[x - from.x + (y - from.y) * across];
        if (!climates) {
            continue;
        }
        ContinentWindLands up;
        for (byte line = 0; line < 3; line++) for (byte i = 0; i <= continent_rain_reach; i++) {
            const int2 cell = continent_wind_cell(wind, (int2) { x, y }, line, i);
            up.lands[line][i] = lands[cell.x - from.x + (cell.y - from.y) * across].x;
        }
        climates[into] = continent_climate_at((uint) world_seed, position, (int2) { x, y }, &up);
    }
}

// a square of regions' grounds and climates at once (NULL for none), `side` a row from its first: what continent_ground_read
//  and continent_climate_read say of each, far sooner where no continent's made
void continent_area_read(ecs* world, entity terrain, lint world_seed, int2 first, int side, byte2* grounds, byte2* climates) {
    const int2 from = region_position_to_continent_position(first);
    const int2 to = region_position_to_continent_position(int2_add(first, int2_single(side - 1)));
    for (int cy = from.y; cy <= to.y; cy++) for (int cx = from.x; cx <= to.x; cx++) {
        const int2 position = { cx, cy }, at = int2_sub(continent_first_region(position), first);
        const int2 low = { int_max(-at.x, 0), int_max(-at.y, 0) };
        const int2 high = { int_min(side - at.x, continent_dividor) - 1, int_min(side - at.y, continent_dividor) - 1 };
        if (!continent_made(world, terrain, position)) {
            continent_area_plan(world_seed, position, low, high, at, side, grounds, climates);
            continue;
        }
        for (int y = low.y; y <= high.y; y++) for (int x = low.x; x <= high.x; x++) {
            const int2 region = { first.x + at.x + x, first.y + at.y + y };
            const int into = at.x + x + (at.y + y) * side;
            grounds[into] = continent_ground_read(world, terrain, world_seed, region);
            if (climates) {
                climates[into] = continent_climate_read(world, terrain, world_seed, region);
            }
        }
    }
}

// a column lies between 4 cells' middles: the lowest corner's region, and how far across to the others, 0 to 1
static inline int2 continent_corner(int2 column, int region_blocks, float2* across) {
    const int2 at = { column.x - region_blocks / 2, column.y - region_blocks / 2 };
    const int2 first = { floor_div(at.x, region_blocks), floor_div(at.y, region_blocks) };
    *across = (float2) { (at.x - first.x * region_blocks) / (float) region_blocks,
        (at.y - first.y * region_blocks) / (float) region_blocks };
    return first;
}

static inline float continent_blend(float a, float b, float c, float d, float2 across) {
    return float_lerp(float_lerp(a, b, across.x), float_lerp(c, d, across.x), across.y);
}
