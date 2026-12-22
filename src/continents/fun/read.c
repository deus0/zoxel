// how high the land lies in a region's cell, from its continent's LandMap. Its continent not made yet, or not there (a road
//  looking past where it streams): planned from the seed, the same byte
static inline byte continent_land_read(ecs* world, entity terrain, lint world_seed, int2 region_position) {
    const int2 position = region_position_to_continent_position(region_position);
    const int2 cell = int2_sub(region_position, continent_first_region(position));
    const entity continent = int2_hashmap_get(zox_get(terrain, ContinentLinks)->value, position);
    if (zox_valid(continent) && !zox_has(continent, Generating)) {
        return getv_LandMap(zox_get(continent, LandMap), continent_map_depth, (byte2) { cell.x, cell.y });
    }
    ContinentPlate plates[continent_plates_near];
    const byte count = continent_plates_round(world_seed, position, plates);
    byte land, uplift;
    continent_land_at(plates, count, (uint) world_seed, position, cell, &land, &uplift);
    return land;
}
