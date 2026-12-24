// The level over regions: a continent is continent_dividor x continent_dividor regions, a cell of its maps a region
//  - under its terrain, found by its position (ContinentLinks), made from the seed as a region near it streams in
//      (terrains/voxel/sys/area_stream.c). The first is round the world's middle, its land runs on into the next
//  - its plates (fun/plates.c), then its maps from them (fun/land.c): how high its land lies, where it's pushed up
//  - what it decides (its coast, high land, ranges, climate, great rivers), regions fill in (doc/plans/terrain_shapes.md)
byte continent_dividor = 32;
#define continent_map_depth 5       // continent_dividor cells along a side
#define continent_plates_min 5
#define continent_plates_max 8
#define continent_sea_level 96      // of a LandMap's 0 to 255: land over it, sea under
#define continent_uplift_still 128  // of an UpliftMap's: closing over it, parting under

#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "dbg/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_continents(ecs* world) {
    zox_module(continents);
    zox_components_continents(world);
    zox_prefabs_continents(world);
    zox_systems_continents(world);
    spawn_continent_sheet(world);
#ifdef zox_tests
    zox_tsts_continents(world);
#endif
}
