/*
 *  Zox Regions
 *      - A World has Many Regions
 *      - Made up of Tunks and Chunks
 *
 *  Regions Have
 *      - Towns
 *      - Highways
 *      - Mountains
 *      - Dungeons
 *
 * */

byte region_dividor = 32;
#define region_lod_none 255    // no streamer: as coarse as it gets
byte region_far = 0;            // regions loaded round a streamer whatever its tunks need (0 only those: the game)
// Regions
// TODO: Recalculate all the RegionLods when Dirty
// NOTE: Kickstart System exists in terrain atm, move those to Tunk/Regions
// Region Sub Spawns:
// TODO: Spawn Towns when region generates

#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "fun/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_regions(ecs* world) {
    zox_module(regions);
    zox_components_regions(world);
    zox_systems_regions(world);
    spawn_prefabs_regions(world);
#ifdef zox_tests
    zox_tsts_regions();
#endif
}
