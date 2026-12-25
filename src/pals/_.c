/*
 * +------------------------------------------------------------------+
 * | Zox Module: Pals                                                 |
 * |                                                                  |
 * |  Zoxballs - Throwing - Capture - Companions                      |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *      - a zoxball thrown at a character draws it in, drops, wobbles, and holds it or bursts
 *      - a caught character is the same entity, its owner's pal (PalOwner): nothing of it is copied or made again
 *      - doc/modules/pals.md
 *
 * */
#include "set/_.c"
#include "com/_.c"
#include "pre/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "sys/_.c"
#include "eve/_.c"
#include "ui/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_pals(ecs* world) {
    zox_module(pals);
    zox_components_pals(world);
    zox_prefabs_pals(world);
    zox_systems_pals(world);
    zox_events_pals(world);
    zox_add_module(pals_ui);
#ifdef zox_tests
    zox_tsts_pals(world);
#endif
}
