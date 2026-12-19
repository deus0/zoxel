// tst: xr_menu_buttons, in play the left controller's menu button pauses and resumes, its Y opens the game menus
//  and closes them (Quest play test: no way to open the game menus, Y paused as the menu button)
//  - in a game on the simulator: the menu button, the pause menu up (3D), the game paused; again, playing on
//  - Y: the player in its game menus, the game going on; again, playing
//  - Y, then B until playing: the open ui closes, then the menus (the taskbar stayed, B closed nothing on the map)
//  - run: bash bsh/tst.sh xr_menu_buttons
int zox_tst_xr_mb_stage = 0;
int zox_tst_xr_mb_frames = 0;
byte zox_tst_xr_mb_paused = 0;
byte zox_tst_xr_mb_resumed = 0;
byte zox_tst_xr_mb_menus = 0;
byte zox_tst_xr_mb_menus_closed = 0;
byte zox_tst_xr_mb_backed = 0;         // B closed the game menus

static inline void zox_tst_xr_mb_next() {
    zox_tst_xr_mb_stage++;
    zox_tst_xr_mb_frames = 0;
}

byte zox_tst_xr_menu_buttons_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
        return 0;
    }
    const entity player = zox_players[0];
    const entity game = zox_get_link(world, player, GameLink);
    const byte game_state = zox_getv(game, GameState);
    const byte player_state = zox_getv(player, PlayerState);
    const int f = ++zox_tst_xr_mb_frames;
    zox_tst_progress(zox_tst_xr_mb_stage * 1000 + f);
    xr_script_buttons[zox_btn_start] = (zox_tst_xr_mb_stage == 0 || zox_tst_xr_mb_stage == 1) && f >= 30 && f < 34;
    xr_script_buttons[zox_btn_y] = zox_tst_xr_mb_stage >= 2 && zox_tst_xr_mb_stage <= 4 && f >= 30 && f < 34;
    xr_script_buttons[zox_btn_b] = zox_tst_xr_mb_stage == 5 && f % 40 >= 30 && f % 40 < 34;
    switch (zox_tst_xr_mb_stage) {
        case 0:
            zox_tst_waiting = "the menu button to pause";
            if (f > 40 && game_state == zox_game_state_paused && zox_valid(get_pause_menu(world))) {
                zox_tst_xr_mb_paused = zox_has(get_pause_menu(world), Canvas3);
                zox_tst_xr_mb_next();
            }
            return f > 300;
        case 1:
            zox_tst_waiting = "the menu button again to play on";
            if (f > 40 && game_state == zox_game_state_playing && player_state == zox_player_state_playing &&
                !zox_valid(get_pause_menu(world))) {
                zox_tst_xr_mb_resumed = 1;
                zox_tst_xr_mb_next();
            }
            return f > 300;
        case 2:
            zox_tst_waiting = "Y to open the game menus";
            if (f > 40 && player_state == zox_player_state_paused && game_state == zox_game_state_playing) {
                zox_tst_xr_mb_menus = 1;
                zox_tst_xr_mb_next();
            }
            return f > 300;
        case 3:
            zox_tst_waiting = "Y again to close them";
            if (f > 40 && player_state == zox_player_state_playing) {
                zox_tst_xr_mb_menus_closed = 1;
                zox_tst_xr_mb_next();
            }
            return f > 300;
        case 4:
            zox_tst_waiting = "Y to open the game menus again";
            if (f > 40 && player_state == zox_player_state_paused) {
                zox_tst_xr_mb_next();
            }
            return f > 300;
        case 5:
            zox_tst_waiting = "B to close them";
            if (f > 40 && player_state == zox_player_state_playing) {
                zox_tst_xr_mb_backed = 1;
                return 1;
            }
            return f > 300;
    }
    return 1;
}

void zox_tst_xr_menu_buttons_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_xr_mb_paused, "the menu button didn't pause (a 3D pause menu)");
    zox_tst_check(zox_tst_xr_mb_resumed, "the menu button again didn't play on");
    zox_tst_check(zox_tst_xr_mb_menus, "Y didn't open the game menus");
    zox_tst_check(zox_tst_xr_mb_menus_closed, "Y again didn't close them");
    zox_tst_check(zox_tst_xr_mb_backed, "B didn't close them");
}

void zox_tsts_xr_menu_buttons(ecs* world) {
    zox_tst_add("xr_menu_buttons", zox_tst_xr_menu_buttons_ready, zox_tst_xr_menu_buttons_check, 120);
    zox_tst_set_setup("xr_menu_buttons", zox_tst_xr_sim_setup, 1);
    zox_tst_set_game("xr_menu_buttons");
}
