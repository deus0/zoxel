static inline int2 region_position_to_continent_position(int2 position) {
    return (int2) { floor_div(position.x, continent_dividor), floor_div(position.y, continent_dividor) };
}

// a region's cell in its continent's maps
static inline int2 region_position_to_continent_cell(int2 position) {
    const int2 continent = region_position_to_continent_position(position);
    return (int2) { position.x - continent.x * continent_dividor, position.y - continent.y * continent_dividor };
}
