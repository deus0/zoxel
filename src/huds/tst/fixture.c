// The huds fixture: a module build boots no game (main.c's does), its menu tests boot this one
//  - the renderer fixture's app, a game linked to it, its devices, the first player and its screen (players, huds'
//    spawn_player_screen), then on the game's boot state (its screen's shaders ready) the start menu, as a game's
//    (gam's game_state observer, spawn_boot_menu)
//  - zox_tst_huds_set_app: a test on the menus, the full app boots its own
#if defined(zox_module_universe) && defined(zox_sdl)
static void zox_tst_huds_boot_menu(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GameState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(GameState, state);
        if (state->value == zox_game_boot) {
            spawn_boot_menu(world);
        }
    }
}

void zox_tst_huds_setup(void) {
    ecs* world = zox_tst_world;
    const entity app = zox_tst_renderer_boot(world, "huds");
    if (!app) {
        return;
    }
    // linked before its boot (Booted, next frame) spawns its players on it
    const entity game = spawn_game(world);
    zox_set_parent(world, game, app);
    zox_link(world, app, GameLink, game);
    spawn_devices_on_app(world, app);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(zox_tst_huds_boot_menu, [in] games.GameState, [none] games.Game, [none] core.Dirty);
}
#define zox_tst_huds_setup_or(fun) zox_tst_huds_setup
#define zox_tst_huds_fixture    // a setup of a test's own boots it too: #ifdef zox_tst_huds_fixture
#else
#define zox_tst_huds_setup_or(fun) fun
#endif

// an app test on the menus (its menus checked, --autostart ignored)
void zox_tst_huds_set_app(const char* name) {
    zox_tst_set_setup(name, zox_tst_huds_setup_or(NULL), 1);
    zox_tst_set_app(name);
}
