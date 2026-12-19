// A fixture: the XR huds in play on the body fixture (body_fixture.c), no new game (the huds' tests, the hands' too)
//  - the body fixture's player and character, then the boot menus taken off the player's canvas and the game and
//    player put in play by their states (play_begin): the huds spawn as a game's do (stats, the action bar)
//  - three stats on the character (health, energy, mana: a bare realm has none), for the stat bars
//  - zox_tst_xr_huds_ready returns 1 once playing, the stat bars and action bar up; rendering's back on (shots)
//  - register with zox_tst_set_setup(name, zox_tst_xr_stick_setup, 1)
int zox_tst_xh_stage = 0;
int zox_tst_xh_frames = 0;

static inline void zox_tst_xh_stats(ecs* world, entity character) {
    const entity health = spawn_stat_state(world, character, prefab_stat_state, 8, 10);
    zox_add(health, StatHealth);
    spawn_stat_state(world, character, prefab_stat_state, 5, 10);
    spawn_stat_state(world, character, prefab_stat_state, 3, 10);
}

byte zox_tst_xr_huds_ready(ecs* world) {
    if (zox_tst_xh_stage == 2) {
        return 1;
    }
    if (zox_tst_xs_fixture_stage < 3) {
        zox_tst_xs_fixture_ready(world);
        return 0;
    }
    const entity player = zox_players[0];
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const entity character = xr_body_character(world);
    if (!zox_tst_xh_stage) {
        rendering = 1;
        const entity start = zox_get_link(world, player, MenuStart);
        if (zox_valid(start)) {
            zox_delete(start);
        }
        const entity main = zox_get_child_by_id(world, canvas, zox_id(MenuMain));
        if (zox_valid(main)) {
            zox_delete(main);
        }
        zox_tst_xh_stats(world, character);
        zox_setv(local_game, GameStateTarget, zox_game_state_play_begin);
        zox_setv(player, PlayerStateTarget, zox_player_state_play_trigger);
        zox_tst_xh_stage = 1;
        return 0;
    }
    zox_tst_waiting = "the game and player playing, the huds up";
    const entity stats = zox_get_child_by_id(world, canvas, zox_id(StatBars));
    const entity actions = zox_get_child_by_id(world, canvas, zox_id(MenuActions));
    if (zox_getv(local_game, GameState) != zox_game_state_playing || zox_getv(player, PlayerState) != zox_player_state_playing ||
        !zox_valid(stats) || !zox_valid(actions) || ++zox_tst_xh_frames < 10)
    {
        return 0;
    }
    zox_tst_xh_stage = 2;
    return 1;
}
