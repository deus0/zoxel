// a player's navigators (its gamepad, a headset's hand) are off while it plays: the stick moves it, not a selection
//  round the action bar (Navigator absent, the navigation systems skip them); on in its menus, a dialogue, a bed, death
//  - turned off, its selection's cleared: in game nothing's selected, its next menus select their first element
void player_state_navigators(ecs* world, entity player, byte state) {
    const byte disabled = state == zox_player_state_play_trigger || state == zox_player_state_play_begin ||
        state == zox_player_state_playing;
    zox_each_child(world, player, zox_id(DeviceNavigator), device) {
        if (disabled) {
            zox_remove(device, Navigator);
            raycaster_select_element(world, device, 0);
        } else {
            zox_add(device, Navigator);
        }
    }
}
