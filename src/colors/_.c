/*
 * +------------------------------------------------------+
 * | Zox Module: Zoxel Colors                             |
 * |                                                      |
 * |  Its realms' colours and its menus', all else picks  |
 * |                                                      |
 * +------------------------------------------------------+
 */
#include "sys/_.c"
#include "eve/_.c"

void import_zoxel_colors(ecs* world) {
    zox_module(zoxel_colors);
    zox_systems_zoxel_colors(world);
    spawn_zoxel_theme(world);   // its menus' colours, before a realm's (sys/colors.c)
    spawn_zoxel_color_picks(world);
    zox_events_zoxel_colors(world);
}
