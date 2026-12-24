byte mrpenguin_mode = 0;
// TODO: Generate Block + Model + Colors in Biomes themselves (single point of edit)
#include "set/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

static void game_sky_screen_ready_event(iter* it) {
    if (!zox_is_players) {
        return;
    }
    zox_sys_world();
    const SkyPalette menu = { { 36, 36, 36 }, { 63, 63, 63 } };
    const SkyPalette playing = { { 55, 140, 235 }, { 55, 140, 235 } };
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
    game_name = "zoxel";
    zox_systems_zoxel(world);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(game_sky_screen_ready_event, [none] apps.ScreenReady);
    zox_on_add(menu_music_boot_event, [none] core.Booted);
    // Initial Zoxel Settings
    initialize_zoxel_settings(world);
    spawn_zoxel_theme(world);   // its menus' colours, before a realm's (sys/colors.c)
    spawn_zoxel_block_graphs(world);   // its own blocks' graphs (blocks/ins), before a realm spawns them
    spawn_actions_zoxel(world);
    zox_events_zoxel(world);
    prefab_characters3_add_voxels(world);  // its characters walk voxel terrain
#ifdef zox_tests
    zox_tsts_zoxel(world);
#endif
}
