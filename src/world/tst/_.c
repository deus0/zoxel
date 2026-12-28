// the game's speed runs and picture tools of its worlds: terrain, towns, dungeons, caves and the sky
#include "sky/_.c"
#include "maps/_.c"
#include "terrains/_.c"
#include "towns/_.c"
#include "dungeons/_.c"
#include "caves/_.c"
#include "town_guards.c"
#include "forest.c"

void zox_tsts_zoxel_world(ecs* world) {
    zox_tsts_town_guards(world);
    zox_tsts_zoxel_sky(world);
    zox_tsts_zoxel_maps(world);
    zox_tsts_zoxel_dungeons(world);
    zox_tsts_zoxel_caves(world);
    zox_tsts_zoxel_terrains(world);
    zox_tsts_zoxel_towns(world);
    zox_tsts_zoxel_forest(world);
}
