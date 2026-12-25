// Game Directory
// zeland: walks a poly terrain (doc/plans/poly_terrains.md), no voxels; a capsule character on the island, an orbit camera
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

static void game_sky_screen_ready_event(iter* it) {
    if (!zox_is_players) {
        return;
    }
    zox_sys_world();
    const SkyPalette menu = { { 120, 170, 220 }, { 200, 220, 235 } };
    const SkyPalette playing = { { 110, 165, 225 }, { 215, 230, 240 } };
    for (int i = 0; i < it->count; i++) {
        const entity game = zox_get_child_by_id(world, it->entities[i], zox_id(Game));
        if (game && !zox_get_link(world, game, Skybox)) {
            const entity sky = spawn_skybox(world, game, shader_skybox);
            initialize_game_sky(world, game, sky, menu, playing);
        }
    }
}

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "zeland";
    zox_game_type = zox_game_mode_poly;
    capsule_front_shade = 1;    // its character has a face to show which way it's turned
    zox_game_camera_mode = zox_camera_state_third_person;
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(game_sky_screen_ready_event, [none] apps.ScreenReady);
    zox_events_zeland(world);
#ifdef zox_tests
    zox_tsts_zeland(world);
#endif
}
