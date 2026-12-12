/*
 * +--------------------------------------------------------------+
 * | Zox Module: Chests                                           |
 * |                                                              |
 * |  Open - Lid - Loot - Items Window - Shut                     |
 * |                                                              |
 * |  Uses: Block Datas - Vodes - Items - Huds - Slots - Sounds   |
 * |                                                              |
 * +--------------------------------------------------------------+
 *
 *  - a chest is a 1 x 1 x 1 block (BlockChest), one model, placed facing its placer (BlockFacing); opened, two
 *    copies of its model cut by its lid's mask (chest_mask_part, at chest_lid_y, models/gen/furniture.c) stand in
 *    for it (chest_parts_make), its lid swung (sys/lid.c); shut, it's whole again
 *  - a right click (activations, chest_use) opens it on the main thread (chest_use_system): its contents, made the first
 *    time with loot from its seed (its realm's and its block's), its block's active bit set then (looted, saved
 *    with its chunk: a looted chest reloaded is empty, its contents aren't saved yet); a "Chest" window of its
 *    slots beside the inventory's, its lid popped and swung open (sys/lid.c), its player's mouse let go and its
 *    controls off (zox_player_state_looting)
 *  - items move between its window and the player's by the usual clicks; their owners follow the slots they're in
 *  - Escape, its window closed, walking off or dying shuts it (sys/window.c chest_close): its lid swings shut
 */
#include "com/_.c"
#include "fun/_.c"
#include "sys/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_chests(ecs* world) {
    zox_module(chests);
    zox_components_chests(world);
    prefab_chest_part = spawn_prefab_chest_part(world, prefab_vox);
    zox_systems_chests(world);
    zox_on_add(chest_on_spawned, [in] blocks.VoxelLocalPosition, [none] vodes3.BlockSpawned,
        (blocks.BlockLink, *), (chunks3.ChunkLink, *));
#if defined(zox_tests) && !defined(zox_module_universe)
    zox_tsts_chests(world);
#endif
}
