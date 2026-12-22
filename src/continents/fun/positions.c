// continent 0's middle is the world's: a new game starts well inside its land
static inline int2 continent_first_region(int2 position) {
    return (int2) { position.x * continent_dividor - continent_dividor / 2,
        position.y * continent_dividor - continent_dividor / 2 };
}

static inline int2 region_position_to_continent_position(int2 position) {
    return (int2) { floor_div(position.x + continent_dividor / 2, continent_dividor),
        floor_div(position.y + continent_dividor / 2, continent_dividor) };
}

// a region's cell in its continent's maps
static inline int2 region_position_to_continent_cell(int2 position) {
    return int2_sub(position, continent_first_region(region_position_to_continent_position(position)));
}
