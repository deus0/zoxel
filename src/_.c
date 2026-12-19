byte mrpenguin_mode = 0;
// TODO: Generate Block + Model + Colors in Biomes themselves (single point of edit)
#include "set/_.c"
#include "sys/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "zoxel";
    zox_systems_zoxel(world);
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_on_add(weather_screen_ready_event, [none] apps.ScreenReady);
    zox_on_add(menu_music_boot_event, [none] core.Booted);
    // Initial Zoxel Settings
    initialize_zoxel_settings(world);
    spawn_zoxel_theme(world);   // its menus' colours, before a realm's (sys/colors.c)
    spawn_zoxel_block_graphs(world);   // its own blocks' graphs (blocks/ins), before a realm spawns them
    zox_events_zoxel(world);
    prefab_characters3_add_voxels(world);  // its characters walk voxel terrain
#ifdef zox_tests
    zox_tsts_zoxel(world);
#endif
}
