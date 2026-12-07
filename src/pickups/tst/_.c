#include "pop.c"
#include "timing.c"

void zox_tsts_pickups(ecs* world) {
    zox_tsts_pickup_timing(world);
#ifndef zox_module_universe
    zox_tsts_pop(world);
    zox_tst_set_app("pickup_pop");
#endif
}
