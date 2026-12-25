// a player pauses the game or plays on (Start, Escape, Enter), leaves the dialogue they are in (Escape), or opens and
//  closes its own game menus (Y, R: the game going on)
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
            const byte state = zox_getv(e, PlayerState);
            if (state == zox_player_state_dialogue_active) {
                const entity process = zox_get_link(world, zox_get_link(world, e, CharacterLink), DialogueProcess);
                if (zox_valid(process)) {
                    request_node_exit(world, process);     // as its window's close button does
                }
            } else if (state != zox_player_state_dialogue_begin) {
                toggle_game_pause(world, e);
            }
        } else if (devices_get_pressed_this_frame(get_input_button(world, e, zox_id(ActionMenus)))) {
            toggle_game_menus(world, e);
        }
    }
    zox_sys_on_end();
} zoxd_system(player_pause_system);
