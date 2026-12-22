// NOTE: Opens the window of the sign a character uses (fun/window.c), on the main thread
void sign_use_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        sign_use_open(world, e);
    }
    zox_sys_on_end();
} zoxd_system(sign_use_system);

// NOTE: A sign's window, each frame: its field focused once it's there, shut as a chest's is (block_window_left)
void sign_window_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SignUseBlock);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SignUseBlock, block);
        const entity player = zox_get_link(world, e, PlayerLink);
        if (!zox_valid(player) || zox_get_link(world, player, SignWindowLink) != e) {
            continue;
        }
        const entity field = zox_get_link(world, e, SignFieldLink);
        if (!zox_has(e, SignFocused) && zox_valid(input_field_label(world, field))) {
            zox_add(e, SignFocused);
            input_field_set_focus(world, field);
        }
        if (block_window_left(world, e, player, block->value)) {
            sign_close(world, player);
        }
    }
    zox_sys_on_end();
} zoxd_system(sign_window_system);
