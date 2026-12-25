#include "drop.c"
#include "timing.c"
#include "pickup_taken.c"
#include "vox_item.c"
#include "npc_one_drop.c"

void zox_tsts_pickups(ecs* world) {
    zox_tsts_pickup_timing(world);
    zox_tsts_pickup_delay(world);
    zox_tsts_coin_drop(world);
    zox_tsts_dropped_vox_item(world);
    zox_tsts_pickup_taken(world);
    zox_tsts_npc_one_drop(world);
}
