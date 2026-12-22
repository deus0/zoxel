// game tests of towns: they play the game (the player, controllers/tst)
#include "town_maps.c"
#include "town_furniture.c"
#include "aesthetic.c"
#include "view_home.c"

void zox_tsts_zoxel_towns(ecs* world) {
    zox_tst_add("town_maps", zox_tst_town_maps_ready, zox_tst_town_maps_check, 120);
    zox_tst_add("town_maps_empty", zox_tst_town_maps_empty_ready, zox_tst_town_maps_empty_check, 120);
    zox_tst_add("town_homes", zox_tst_town_homes_ready, zox_tst_town_homes_check, 120);
    zox_tst_add("home_glow", zox_tst_home_glow_ready, zox_tst_home_glow_check, 120);
    zox_tst_set_game("home_glow");
    zox_tst_add("home_foundations", zox_tst_player_spawn_ready, zox_tst_home_foundations_check, 120);
    zox_tst_set_setup("home_foundations", zox_tst_home_foundations_setup, 0);
    // game flow, failing (doc/todo/bugs.md, Game tests to reduce): a game test till its check has a minimal test
    zox_tst_set_game("home_foundations");
    zox_tst_add("town_view", zox_tst_town_view_ready, zox_tst_town_view_check, 120);
    zox_tst_set_setup("town_view", zox_tst_town_view_setup, 0);
    // game flow, failing (doc/todo/bugs.md, Game tests to reduce): a game test till its check has a minimal test
    zox_tst_set_game("town_view");
    zox_tst_add("block_table", zox_tst_town_homes_ready, zox_tst_block_table_check, 120);
    static const char* app_tests[] = { "block_table", "town_homes", "town_maps", "town_maps_empty" };
    for (uint i = 0; i < sizeof(app_tests) / sizeof(*app_tests); i++) {
        zox_tst_set_app(app_tests[i]);
    }
    zox_tst_add("town_furniture", zox_tst_home_glow_ready, zox_tst_town_furniture_check, 120);
    zox_tst_set_game("town_furniture");
    zox_tst_add("highways", zox_tst_highways_ready, zox_tst_highways_check, 120);
    zox_tst_set_game("highways");
    zox_tst_add("aesthetic_town", zox_tst_aesthetic_town_ready, zox_tst_aesthetic_town_check, 240);
    zox_tst_add("aesthetic_particles", zox_tst_aesthetic_particles_ready, zox_tst_aesthetic_particles_check, 240);
    zox_tst_set_app("aesthetic_town");
    zox_tst_set_app("aesthetic_particles");
    zox_tst_set_tool("aesthetic_town");        // the readme screenshots (bsh/tools/view_town.sh)
    zox_tst_set_tool("aesthetic_particles");   // bsh/tools/view_particles.sh
    zox_tst_add("view_home", zox_tst_view_home_ready, zox_tst_view_home_check, 240);
    zox_tst_set_app("view_home");
    zox_tst_set_tool("view_home");
}
