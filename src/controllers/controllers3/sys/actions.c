// a player steps through its actions, or picks one by its place
void actions_shortcut_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity pick = get_input_action(world, e, zox_id(ActionPick));
        if (pick && devices_get_pressed_this_frame(zox_getv(pick, ZeviceButton))) {
            set_player_action(world, e, (byte) zox_getv(pick, ZeviceStick).x);
        }
        if (devices_get_pressed_this_frame(get_input_button(world, e, zox_id(ActionStepBack)))) {
            player_action_ui_move(world, e, -1);
        } else if (devices_get_pressed_this_frame(get_input_button(world, e, zox_id(ActionStepNext)))) {
            player_action_ui_move(world, e, 1);
        }
    }
    zox_sys_on_end();
} zoxd_system(actions_shortcut_system);
