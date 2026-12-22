// NOTE: An open chest's window, each frame: its items' owners kept (fun/open.c chest_items_owned), shut on Escape,
//  its window closed, its character dead or out of reach (block_window_left), or its chest gone (mined, unloaded)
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
        const byte shut = !zox_valid(contents) || block_window_left(world, e, player, use_block->value);
        if (!shut) {
            chest_items_owned(world, character, contents);
        } else {
            chest_close(world, player);
        }
    }
    zox_sys_on_end();
} zoxd_system(chest_window_system);
