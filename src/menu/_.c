/*
 * +------------------------------------------------------+
 * | Zox Module: Zoxel Menu                               |
 * |                                                      |
 * |  The main menu's own realm: a square of dungeon      |
 * |  halls, someone walking round it, seen by their eyes |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *  doc/design/games.md#zoxels-main-menu
 */
#include "set/_.c"
#include "com/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_zoxel_menu(ecs* world) {
    zox_module(zoxel_menu);
    zox_components_zoxel_menu(world);
    zox_systems_zoxel_menu(world);
    zox_events_zoxel_menu(world);
#ifdef zox_tests
    zox_tsts_zoxel_menu(world);
#endif
}
