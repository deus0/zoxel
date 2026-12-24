#include "positions.c"
#include "land.c"
#include "climate.c"
#include "area.c"
#include "continent_blend.c"

void zox_tsts_continents(ecs* world) {
    (void) world;
    zox_tst_add("continent_positions", zox_tst_continent_positions_ready, NULL, 5);
    zox_tst_add("continent_land", zox_tst_continent_land_ready, NULL, 10);
    zox_tst_add("continent_climate", zox_tst_continent_climate_ready, NULL, 10);
    zox_tst_add("continent_area", zox_tst_continent_area_ready, NULL, 20);
    zox_tst_add("continent_maps", zox_tst_continent_maps_ready, NULL, 10);
    zox_tst_add("continent_blend", zox_tst_continent_blend_ready, NULL, 10);
}
