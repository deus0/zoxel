// Caves' tests: a chunk carved by hand made worms (carve.c), regions of an explicit world's terrain planning theirs, their
//  paths open from chunk to chunk and region to region (worms.c), their ways up (mouths.c), the box a segment
//  reaches worked out by hand (cave_reach.c)
#include "carve.c"
#include "regions.c"
#include "worms.c"
#include "mouths.c"
#include "cave_reach.c"

void zox_tsts_caves() {
    zox_tst_add("cave_carve", zox_tst_cave_carve_ready, zox_tst_cave_carve_check, 10);
    zox_tst_set_setup("cave_carve", NULL, 1);
    zox_tst_add("cave_worms", zox_tst_cave_regions_ready, zox_tst_cave_worms_check, 30);
    zox_tst_set_setup("cave_worms", zox_tst_world_setup, 1);
    zox_tst_add("cave_mouths", zox_tst_cave_regions_ready, zox_tst_cave_mouths_check, 30);
    zox_tst_set_setup("cave_mouths", zox_tst_world_setup, 1);
    zox_tst_add("cave_reach", zox_tst_cave_reach_ready, zox_tst_cave_reach_check, 10);
    zox_tst_set_setup("cave_reach", NULL, 1);
}
