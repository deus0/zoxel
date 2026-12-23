// The realm's in game music (generated): the overworld's (track 0), played when the player's character spawns, and
//  a town's own, made as it's first walked into (town_music_entered): in the realm's style, each from its own seed
//  - the main menu's music is on the game (spawn_menu_music), it lasts from boot

void music_realm_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Seed);
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Seed, seed);
        zox_sys_o(GenerateCounter, counter);
        generate_step_end(world, e, zox_id(GeneratePlaylists), counter);
        const entity playlist = spawn_playlist(world, e);
        spawn_realm_song(world, playlist, seed->value, 0, 0);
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

// towns are 64 to 160 blocks a side (region_towns_system)
#define town_song_village 96
#define town_song_city 128

// how calm a town's song is, by its size: the smaller the calmer, the largest livelier but never as an overworld's
static byte town_song_calm(byte2 size) {
    const int side = (size.x + size.y) / 2;
    return side < town_song_village ? song_calm_max : side < town_song_city ? 2 : 1;
}

// a player's character entering a town (InTown, in_town_system) plays the town's song, leaving it the overworld's
void town_music_entered(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity town = zox_get_link(world, e, TownLink);
        const entity realm = zox_get_link(world, e, RealmLink);
        if (!zox_valid(town) || !zox_valid(realm)) {
            continue;
        }
        crossfade_music(world, zox_get_link(world, realm, GameLink),
            place_song(world, town, zox_getv(realm, Seed), town_song_calm(zox_getv(town, TownSize))));
    }
}

// a player's character walking out of a town (TownLeft) plays the overworld's music
void town_music_left(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        play_realm_music(world, zox_get_link(world, e, RealmLink));
    }
}
