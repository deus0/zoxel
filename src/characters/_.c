/*
 * +------------------------------------------------------+
 * | Zox Module: Zoxel Characters                         |
 * |                                                      |
 * |  Its realms' bodies, gear, stats, skills and npcs    |
 * |                                                      |
 * +------------------------------------------------------+
 */
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif


void import_zoxel_characters(ecs* world) {
    zox_module(zoxel_characters);
    zox_systems_zoxel_characters(world);
    prefab_characters3_add_voxels(world);   // they walk voxel terrain
    spawn_player_genes(world);
#ifdef zox_tests
    zox_tsts_zoxel_characters(world);
#endif
}
