// The level over regions: a continent is continent_dividor x continent_dividor regions, a cell of its maps a region
//  - under its terrain, found by its position (ContinentLinks), made from the seed as a region near it streams in
//      (terrains/voxel/sys/area_stream.c)
//  - what it decides (its coast, high land, ranges, climate, great rivers), regions fill in (doc/plans/terrain_shapes.md)
byte continent_dividor = 32;

#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_continents(ecs* world) {
    zox_module(continents);
    zox_components_continents(world);
    zox_prefabs_continents(world);
#ifdef zox_tests
    zox_tsts_continents(world);
#endif
}
