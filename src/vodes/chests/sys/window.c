// NOTE: An open chest's window, each frame: its items' owners kept (fun/open.c chest_items_owned), shut on Escape,
//  its window closed, its character dead or out of reach (chest_reach blocks), or its chest gone (mined, unloaded)
void chest_window_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ChestUseBlock);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ChestUseBlock, use_block);
        const entity player = zox_get_link(world, e, PlayerLink);
        if (!zox_valid(player) || zox_get_link(world, player, ChestWindowLink) != e) {
            continue;
        }
        const entity character = zox_get_link(world, player, CharacterLink);
        const entity contents = zox_get_link(world, e, ChestContentsLink);
        byte shut = !zox_valid(character) || !zox_valid(contents) || zox_has(e, UIClosing) || zox_has(character, Dead) ||
            chest_player_escaped(world, player);
        if (!shut) {
            chest_items_owned(world, character, contents);
            const entity terrain = zox_get_link(world, character, TerrainLink);
            const float block = zox_valid(terrain) ? zox_getv(terrain, BlockScale) : 1;
            const float3 middle = float3_scale(float3_add(int3_to_float3(use_block->value), float3_single(0.5f)), block);
            shut = float3_distance(zox_getv(character, Position3D), middle) > chest_reach * block;
        }
        if (shut) {
            chest_close(world, player);
        }
    }
    zox_sys_on_end();
} zoxd_system(chest_window_system);
