/*
 * zoxel, the game: its sub modules' folders, each a module of its own (doc/engine/modules.md#games), then what plays them
 *
 *  - colors, blocks, items, characters, story, world: what its realms are made of
 *  - here: its settings, menus, camera and the tests that play it
 */
// TODO: Generate Block + Model + Colors in Biomes themselves (single point of edit)
#include "set/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "zoxel";
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    // Initial Zoxel Settings
    initialize_zoxel_settings(world);
    zox_add_module(zoxel);      // its sub modules (modules.h, generated)
    spawn_actions_zoxel(world);
    zox_events_zoxel(world);
#ifdef zox_tests
    zox_tsts_zoxel(world);
#endif
}
