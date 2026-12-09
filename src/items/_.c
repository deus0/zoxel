/*
 * +------------------------------------------------------+
 * | Zox Module: Items                                    |
 * |                                                      |
 * |  Inventory - Consumables - Materials - Loot - State  |
 * |                                                      |
 * +------------------------------------------------------+
 */
byte max_stack_quantity = 255;
byte zox_disable_textured_items = 0;
#include "com/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "ui/_.c"
#include "fun/_.c"
#include "sys/_.c"
#include "eve/_.c"
#include "consumables/_.c"
#include "dbg/_.c"
#include "tst/_.c"

void import_items(ecs* world) {
    zox_module(items);
    zox_components_items(world);
    zox_systems_items(world);
    zox_add_module(items_ui);
    zox_add_module(consumables);
    zox_prefabs_items(world);
    zox_events_items(world);
#ifdef zox_tests
    zox_tsts_items(world);
#endif
}
