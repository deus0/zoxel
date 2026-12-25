// a player out of their game menus (resumed, a chest shut, dead, the game ended) with something still held on the mouse: it
//  goes back to where they picked it up
void player_state_held(ecs* world, entity player, byte state) {
    if (state == zox_player_state_resume_begin || state == zox_player_state_playing ||
        state == zox_player_state_respawn_begin || state == zox_player_state_the_end)
    {
        data_ui_return_held(world, get_player_data_mouse(world, player));
    }
}
