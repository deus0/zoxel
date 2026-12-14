#include "drop.c"
#include "timing.c"

void zox_tsts_pickups(ecs* world) {
    zox_tsts_pickup_timing(world);
    zox_tsts_coin_drop(world);
}
