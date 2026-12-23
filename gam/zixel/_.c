#include "blocks/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

static void game_sky_screen_ready_event(iter* it) {
    if (!zox_is_players) {
        return;
    }
    zox_sys_world();
    const SkyPalette menu = { { 33, 33, 166 }, { 33, 33, 166 } };
    const SkyPalette playing = { { 92, 156, 214 }, { 168, 208, 232 } };
    for (int i = 0; i < it->count; i++) {
        const entity game = zox_get_child_by_id(world, it->entities[i], zox_id(Game));
        if (game && !zox_get_link(world, game, Skybox)) {
            const entity sky = spawn_skybox2(world, game, 0);
            initialize_game_sky(world, game, sky, menu, playing);
        }
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "zixel";
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_events_zixel(world);
    zox_on_add(game_sky_screen_ready_event, [none] apps.ScreenReady);
#ifdef zox_tests
    zox_tsts_zixel();
#endif
    zox_game_type = zox_game_mode_2D;
    zox_game_camera_mode = zox_camera_state_2D;
    set_block_texture_edge(world, zox_outline_type_none);
    // set_prefab_debug_label(world, &get_label_character2_player);
}
