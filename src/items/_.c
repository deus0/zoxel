/*
 * +------------------------------------------------------+
 * | Zox Module: Zoxel Items                              |
 * |                                                      |
 * |  Its realms' items: blocks, coins, food, potions     |
 * |                                                      |
 * +------------------------------------------------------+
 */
#include "sys/_.c"

void import_zoxel_items(ecs* world) {
    zox_module(zoxel_items);
    zox_systems_zoxel_items(world);
}
