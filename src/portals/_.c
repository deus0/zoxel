/*
 * +------------------------------------------------------------------+
 * | Zox Module: Portals                                              |
 * |                                                                  |
 * |  Doorways - Pairs - Views - Traversal                            |
 * |                                                                  |
 * +------------------------------------------------------------------+
 *
 *      - two places joined: each shows what's past the other, and what goes in one comes out of the other
 *      - knows nothing of what opens them (skills/portals does)
 *      - doc/modules/portals.md
 *
 * */
#include "set/_.c"
#include "com/_.c"
#include "fun/_.c"
#include "pre/_.c"
#include "ins/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_portals(ecs* world) {
    zox_module(portals);
    zox_components_portals(world);
    spawn_prefabs_portals(world);
    zox_systems_portals(world);
#ifdef zox_tests
    zox_tsts_portals(world);
#endif
}
