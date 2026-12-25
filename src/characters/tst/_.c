// what its characters are, in game: their bodies and clothes, stats, how they look
#include "characters/_.c"
#include "parts/_.c"
#include "stats/_.c"
#include "models/_.c"
#include "npc_clothes.c"

void zox_tsts_zoxel_characters(ecs* world) {
    zox_tsts_zoxel_bodies(world);
    zox_tsts_zoxel_parts(world);
    zox_tsts_zoxel_stats(world);
    zox_tsts_zoxel_models(world);
    zox_tsts_npc_clothes(world);
    zox_tst_set_app("npc_clothes");
}
