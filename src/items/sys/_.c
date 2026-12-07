#include "activate.c"
#include "death.c"
#include "state.c"
#include "../eve/quantity_zero.c"

void zox_systems_items(ecs* world) {
    // NOTE: Timing issues due to Queue Clearing
    zox_system_1(
        item_activate_system,
        zoxp_spawn,
        [in] timers.Activate,
        [in] items.Quantity,
        [none] ItemBlock
    );
    zox_system_1(
        quantity_zero_system,
        zoxp_spawn,
        [in] items.Quantity,
        [none] items.Item
    );
    // States
    zox_system(
        quantity_dirty_system,
        zoxp_remove,
        [none] items.QuantityDirty
    );
}
