/*
 * +--------------------------------------------------------------+
 * | Zox Module: Activations                                      |
 * |                                                              |
 * |  Right Click - Blocks By Kind                                |
 * |                                                              |
 * |  Uses: Raycasts - Doors - Beds                               |
 * |                                                              |
 * +--------------------------------------------------------------+
 *
 *  - a right click (TriggerActionB) on a block in reach uses it, by its kind (its tag): a door (BlockDoor) opens or
 *    closes (doors, door_toggle), a bed (BlockBed) is slept in (beds, character_sleep), a sign is reworded (signs,
 *    sign_use), a gravity cube (BlockGravity)
 *    switches on or off (block_toggle), flipping gravity round it (src/terrains/voxel/gravity)
 *  - any entity with TriggerActionB, RaycastVoxelData and RaycastRange: a player's character today, npcs later; or
 *    a caster for a character (CharacterLink: an XR left hand, its own ray) in the character's range
 */
#include "sys.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_activations(ecs* world) {
    zox_module(activations);
    zox_system(
        block_activate_system,
        zoxp_update,
        [in] core.TriggerActionB,
        [in] vrays.RaycastVoxelData,
        [none] !raycasts.RaycastHanded
    );
#if defined(zox_tests) && !defined(zox_module_universe)
    zox_tsts_activations(world);
#endif
}
