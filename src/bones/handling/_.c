/*
 * +------------------------------------------------------+
 * | Zox Module: Handling (bones submodule)               |
 * |                                                      |
 * |  Bodies reach for, hold, drag and push loose things  |
 * |                                                      |
 * +------------------------------------------------------+
 *
 *  - body_hold, body_push, body_reach, body_reach_point, body_let_go (fun/handling.c): what a body's hands are to do
 *  - its hands go to the real thing, round it, and stay where they touch it; the thing's moved by their pull alone
 *    (Grips3D, physics3/loose3), and the body feels it back: it leans, bends and loses its balance by it
 *  - its limbs are what its skeleton has: any number of arms of any length, its head without any
 */
// its tests are included with the bones' (bones/tst/_.c), on their bodies; its components are included with the bones' (bones/_.c): its load leans the body (sys/arm_control.c)
#include "fun/_.c"
#include "sys/_.c"

void import_handling(ecs* world) {
    zox_module(handling);
    zox_components_handling(world);
    zox_systems_handling(world);
}
