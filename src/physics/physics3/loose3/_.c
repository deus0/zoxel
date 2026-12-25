/*
 * +------------------------------------------------------+
 * | Zox Module: Loose3 (physics3 submodule)              |
 * |                                                      |
 * |  Loose bodies: pushed, stacked, held and dragged     |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *  - a Loose3D body (a crate) is a turned box with a Mass; whoever stands (Balanced) pushes it and it pushes back
 *  - Grips3D: a body's hands on loose ones, each a spring to a place, no stronger than it is (bones/handling)
 *  - all worked out together, once a frame, then handed over as forces (doc/modules/physics.md)
 */
#include "com/_.c"
#include "fun/_.c"
#include "ins/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_loose3(ecs* world) {
    zox_module(loose3);
    zox_components_loose3(world);
    zox_systems_loose3(world);
#ifdef zox_tests
    zox_tsts_loose3();
#endif
}
