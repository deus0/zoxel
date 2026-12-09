/*
 * +------------------------------------------------------------------+
 * | Zox Module: Crafting                                             |
 * |                                                                  |
 * |  Recipes - Materials - Stations - Crafting - Production          |
 * |                                                                  |
 * +------------------------------------------------------------------+
 */
#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"

void import_crafting(ecs* world) {
    zox_module(crafting);
    zox_components_crafting(world);
    zox_systems_crafting(world);
    spawn_prefabs_crafting(world);
}
