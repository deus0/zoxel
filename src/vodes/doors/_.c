/*
 * +--------------------------------------------------------------+
 * | Zox Module: Doors                                            |
 * |                                                              |
 * |  Open - Close - Swing - Pass Through                         |
 * |                                                              |
 * |  Uses: Block Datas - Vodes - Raycasts - Sounds - Collisions  |
 * |                                                              |
 * +--------------------------------------------------------------+
 *
 *  - a door is a 1 x 2 x 1 block (BlockDoor, items/fun/multi_block.c): its base and a filler above
 *  - its open state is on in its parts' chunks' ActiveOctree (chunks3/fun/active.c, toggled by block_toggle):
 *    saved with its chunk, and terrain collisions skip it (its collider zox_block_open, src/terrains/voxel/collisions/sys/intersect2.c)
 *  - a right click on it toggles it (activations, door_toggle), with a creak or a thump
 *  - its block vox swings about its hinge to the state (sys/swing.c), spawned already swung (BlockSpawned observer)
 */
#include "com/_.c"
#include "fun/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_doors(ecs* world) {
    zox_module(doors);
    zox_components_doors(world);
    zox_systems_doors(world);
    zox_on_add(door_on_spawned, [in] blocks.VoxelLocalPosition, [none] vodes3.BlockSpawned,
        (blocks.BlockLink, *), (chunks3.ChunkLink, *));
    zox_on_add(on_door_sound, [none] doors.DoorSound);
#if defined(zox_tests) && !defined(zox_module_universe)
    zox_tsts_doors(world);
#endif
}
