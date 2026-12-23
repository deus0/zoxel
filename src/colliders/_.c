/*
 * +------------------------------------------------------+
 * | Zox Module: Colliders                                |
 * |                                                      |
 * |  Shapes - What touches what                          |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *      - finds contacts, moves nothing: physics answers them. Knows no chunks, blocks or terrains
 *      - doc/modules/colliders.md
 *
 * */
#include "com/_.c"
#include "colliders2/_.c"
#include "colliders3/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_colliders(ecs* world) {
    zox_module(colliders);
    zox_components_colliders(world);
    zox_add_module(colliders2);
    zox_add_module(colliders3);
#ifdef zox_tests
    zox_tsts_colliders();
#endif
}
