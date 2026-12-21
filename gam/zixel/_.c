#include "blocks/_.c"
#include "eve/_.c"
#ifdef zox_tests
#include "tst/_.c"
#endif

void import_zoxgame(ecs* world) {
    zox_module(zoxgame);
    game_name = "zixel";
    zox_on_add(game_ui_players_ready_event, [none] players.PlayersReady);
    zox_events_zixel(world);
#ifdef zox_tests
    zox_tsts_zixel();
#endif
    zox_game_type = zox_game_mode_2D;
    zox_game_camera_mode = zox_camera_state_2D;
    menu_sky_color = (color_rgb) { 33, 33, 166 };
    menu_sky_bottom_color = (color_rgb) { 33, 33, 166 };
    game_sky_color = (color_rgb) { 22, 177, 33 };
    game_sky_bottom_color = (color_rgb) { 22, 177, 33 };
    // viewport_clear_color = menu_sky_bottom_color;
    // set_prefab_debug_label(world, &get_label_character2_player);
}
