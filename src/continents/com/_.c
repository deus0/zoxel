zox_tag(Continent);
zox_tag(ContinentLink);                 // a region -> the continent it's in
zoxc_int2(ContinentPosition);
zoxc_hashmap(ContinentLinks, int2)      // a terrain's, by their positions
// a cell a region (fun/land.c)
zoxc_packed_quadtree(LandMap);          // how high the land lies, the sea at continent_sea_level
zoxc_packed_quadtree(UpliftMap);        // how hard its plates close there, or part (continent_uplift_still neither)
zoxc_packed_quadtree(TemperatureMap);   // its climate (fun/climate.c). A region's own too, finer (biomes/sys/climate_maps.c)
zoxc_packed_quadtree(HumidityMap);
// a plate, its continent's child: a piece of ground moving one way
zox_tag(LandPlate);
zoxc_float2(PlatePosition);             // in its continent's cells
zoxc_float2(PlateDrift);                // the way it moves, 1 at the fastest
zoxc_byte(PlateHeight);                 // as a LandMap's
zox_tag(GeneratePlates);                // a continent's plates to spawn, then its maps to make: its work
zox_tag(GenerateLand);

void zox_components_continents(ecs* world) {
    zoxd_tag(Continent);
    zoxd_nf_link(ContinentLink);
    zoxd_int2(ContinentPosition);
    zoxd_hashmap(ContinentLinks);
    zoxd_quadtree(LandMap);
    zoxd_quadtree(UpliftMap);
    zoxd_quadtree(TemperatureMap);
    zoxd_quadtree(HumidityMap);
    zoxd_tag(LandPlate);
    zoxd_float2(PlatePosition);
    zoxd_float2(PlateDrift);
    zoxd_byte(PlateHeight);
    zoxd_tag_event(GeneratePlates);
    zoxd_tag_event(GenerateLand);
}
