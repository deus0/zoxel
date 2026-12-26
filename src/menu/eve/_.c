// a realm for the main menu, its game's child: only the steps it asks for (sys/_.c). It has no name and no FolderPath,
//  so nothing of it is saved, and it's never its game's realm (RealmLink)
static entity spawn_main_menu_realm(ecs* world, entity game) {
    zox_instance(prefab_realm);
    zox_name("menu_realm");
    zox_add(e, MainMenuRealm);
    zox_set_parent(world, e, game);
    zox_setv(e, Seed, menu_realm_seed);
    zox_setv(e, GenerateCounter, 5);
    zox_add(e, GenerateTheme);
    zox_add(e, GenerateShapes);     // its walker's body
    zox_add(e, GenerateBodies);
    zox_add(e, GenerateMenuBlocks);
    zox_add(e, GenerateMenuHalls);
    return e;
}

// the start or main menu came up: its realm behind it, one till a game loads
static void menu_realm_open_event(iter* it) {
    zox_sys_world();
    const entity game = local_game;
    if (zoxel_menu_realm && zox_valid(game) && zox_getv(game, GameState) <= zox_game_boot &&
        !zox_valid(zox_get_child_by_id(world, game, zox_id(MainMenuRealm)))) {
        spawn_main_menu_realm(world, game);
    }
}

// a game loads, the screen faded: it goes with all it made, the camera let go of its walker
static void menu_realm_close_event(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GameState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(GameState, state);
        const entity realm = zox_get_child_by_id(world, it->entities[i], zox_id(MainMenuRealm));
        if (state->value == zox_game_load_faded && zox_valid(realm)) {
            const entity camera = zox_get_link(world, zox_players[0], CameraLink);
            const entity walker = zox_get_link(world, camera, CharacterLink);
            if (zox_valid(walker) && zox_get_link(world, walker, RealmLink) == realm) {
                camera_detach(world, camera);
            }
            zox_delete(realm);
        }
    }
}

void zox_events_zoxel_menu(ecs* world) {
    zox_on_add(menu_realm_open_event, [none] huds.MenuStart);
    zox_on_add(menu_realm_open_event, [none] huds.MenuMain);
    zox_on_add(menu_realm_close_event, [in] games.GameState, [none] games.Game, [none] core.Dirty);
}
