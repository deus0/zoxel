#include "sounds.c"

#include "pop.c"
#include "drops.c"

void zox_systems_pickups(ecs* world) {
    zox_system_1(
        character_item_drop_system,
        zoxp_spawn,
        [in] transforms3.Position3D,
        [none] core.DeathDirty,
        [none] characters.Character
    );
    zox_system_1(
        terrain_item_drop_system,
        zoxp_spawn,
        [in] chunks3.VoxelNodeQueue,
        [in] transforms3.Position3D,
        [in] blocks.BlockScale,
        [none] chunks3.Chunk3
    );
    zox_system_1(
        pickup_sound_system,
        zoxp_spawn,
        [in] PickedUp,
        [none] Pickup
    );
    zox_system(
        pickup_pop_system,
        zoxp_update,
        [in] PickupPopStart,
        [in] PickupPopEnd,
        [in] PickupPopHeight,
        [in] PickupPopTime,
        [in] PickedUp,
        [out] transforms3.Position3D,
        [none] PickupPop
    );
}
