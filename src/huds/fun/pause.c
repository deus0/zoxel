// the game paused, or played on, for every player: by the game's state (a player in its menus is paused)
void toggle_game_pause(ecs* world, entity player) {
    const entity game = zox_get_link(world, player, GameLink);
    const byte state = zox_valid(game) ? zox_getv(game, GameState) : zox_game_none;
    if (state == zox_game_state_playing || state == zox_game_state_paused) {
        zox_setv(game, GameStateTarget, state == zox_game_state_paused ? zox_game_state_playing : zox_game_state_paused);
    }
}

// from touch_ui
void button_event_pause_game(ecs* world, const ClickEventData event) {
    toggle_game_pause(world, event.clicker);
}

// a player's own game menus (the taskbar and its uis) opened or closed, the game going on: Y, R, a touch button
//  - not while the game's paused (its pause menu's up) or the player's between states
void toggle_game_menus(ecs* world, entity player) {
    const entity game = zox_get_link(world, player, GameLink);
    if (!zox_valid(game) || zox_getv(game, GameState) != zox_game_state_playing || zox_getv(player, PlayerStateDirty)) {
        return;
    }
    const byte state = zox_getv(player, PlayerState);
    if (state != zox_player_state_playing && state != zox_player_state_paused) {
        return;
    }
    zox_setv(player, PlayerState, state == zox_player_state_paused ? zox_player_state_resume_begin : zox_player_state_pause_begin);
    zox_setv(player, PlayerStateDirty, zox_dirty_trigger);
    zox_add(player, Dirty);
}

void button_event_game_menus(ecs* world, const ClickEventData event) {
    toggle_game_menus(world, event.clicker);
}
