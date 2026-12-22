// a player pauses the game or plays on (Start, Escape, Enter), or opens and closes its own game menus (Y, R: the game
//  going on)
void player_pause_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerStateDirty);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerStateDirty, dirty);
        if (dirty->value) {
            continue;
        }
        if (devices_get_pressed_this_frame(get_input_button(world, e, zox_id(ActionPause)))) {
            toggle_game_pause(world, e);
        } else if (devices_get_pressed_this_frame(get_input_button(world, e, zox_id(ActionMenus)))) {
            toggle_game_menus(world, e);
        }
    }
    zox_sys_on_end();
} zoxd_system(player_pause_system);
