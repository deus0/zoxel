// The realm's in game music (generated): the overworld's (track 0), played when the player's character spawns, and
//  its towns' (track 1), played inside one (town_music_entered)
//  - the main menu's music is on the game (spawn_menu_music), it lasts from boot
void music_realm_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        generate_step_end(world, e, zox_id(GeneratePlaylists), counter);
        entity playlist_game = spawn_playlist(world, e);
        entity generated_music = spawn_music_generated(
            world,
            prefab_music_generated,
            666,
            instrument_soft_piano,
            (float2) { 1.0f, 1.4f }
        );
        add_music(world, playlist_game, generated_music);
        // in towns (track 1, town_music_entered): its own tune, a calmer flute
        add_music(world, playlist_game, spawn_music_generated(world, prefab_music_generated, 4242, instrument_flute,
            (float2) { 0.8f, 1.0f }));
        zox_logv("Realm [musics] [X] spawned.");
    }
    zox_sys_on_end();
} zoxd_system(music_realm_spawn_system);

// a realm starts generating (core Generating): its music is work to do
void realm_music_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GeneratePlaylists));
}

// The main menu's music, on the app's game, from boot (spawn_menu_music_on, musics)
void spawn_menu_music(ecs* world, entity app) {
    const entity game = zox_valid(app) ? zox_get_child_by_id(world, app, zox_id(Game)) : 0;
    if (!zox_valid(game)) {
        zox_loge("[spawn_menu_music] Invalid [game]");
        return;
    }
    local_music = spawn_menu_music_on(world, game);
}

void menu_music_boot_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        spawn_menu_music(world, it->entities[i]);
    }
}

// a player's character entering a town (InTown, in_town_system) plays the town's music, leaving it the overworld's
void town_music_entered(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        play_realm_track(world, zox_get_link(world, e, RealmLink), 1);
    }
}

// a player's character walking out of a town (TownLeft) plays the overworld's music
void town_music_left(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        play_realm_track(world, zox_get_link(world, e, RealmLink), 0);
    }
}
