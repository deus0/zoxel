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

void zox_events_zoxel_world(ecs* world) {
    zox_on_add(game_sky_screen_ready_event, [none] apps.ScreenReady);
    zox_on_add(menu_music_boot_event, [none] core.Booted);
    zox_on_add(character_music_event, [none] towns.InTown, [none] players.PlayerCharacter);
    zox_on_add(character_music_event, [none] towns.TownLeft, [none] players.PlayerCharacter);
    zox_on_add(character_music_event, [none] combat.InBattle, [none] players.PlayerCharacter);
    zox_on_add(character_music_event, [none] combat.BattleOver, [none] players.PlayerCharacter);
}
