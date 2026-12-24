// tst: sky_game_palette, a game's own sky is set while it loads and a biome's asked for after it stays as play begins
//  - run: bash bsh/tst.sh sky_game_palette
static void sky_game_palette_state(ecs* world, entity game, byte state) {
    zox_setv(game, GameState, state);
    zox_remove(game, Dirty);
    zox_add(game, Dirty);
}

static void sky_game_palette_test_check(ecs* world) {
    const entity game = zox_new();
    const entity sky = zox_new();
    const SkyPalette menu = { color_rgb_red, color_rgb_red }, playing = { color_rgb_green, color_rgb_green };
    const color_rgb biome = color_rgb_blue;
    zox_add(game, Game);
    add_sky_components(world, sky);
    initialize_game_sky(world, game, sky, menu, playing);
    sky_game_palette_state(world, game, zox_game_load_faded);
    zox_tst_check(sky_color_equals(zox_getv(sky, ColorRGB), playing.top), "a loading game didn't set its own sky");
    request_sky_blend(world, sky, biome, biome);
    zox_setv(sky, SkyBlend, 1);
    sky_game_palette_state(world, game, zox_game_state_play_begin);
    zox_tst_check(sky_color_equals(zox_getv(sky, ColorRGB), biome), "play began and the biome's sky was lost");
    sky_game_palette_state(world, game, zox_game_none);
    zox_tst_check(sky_color_equals(zox_getv(sky, ColorRGB), menu.top), "back in the menu its sky wasn't set");
    zox_delete(sky);
    zox_delete(game);
}

static void zox_tsts_sky_game_palette(void) {
    zox_tst_add("sky_game_palette", sky_blend_test_ready, sky_game_palette_test_check, 10);
    zox_tst_set_setup("sky_game_palette", NULL, 1);
}
