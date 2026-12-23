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
