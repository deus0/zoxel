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
#ifdef zox_tests
#include "tst/menu.c"
#endif

void import_crafting(ecs* world) {
    zox_module(crafting);
    zox_components_crafting(world);
    zox_systems_crafting(world);
    spawn_prefabs_crafting(world);
#ifdef zox_tests
    zox_tst_add("crafting_menu", zox_tst_crafting_menu_ready, NULL, 10);
    zox_tst_set_setup("crafting_menu", NULL, 1);
#endif
}
