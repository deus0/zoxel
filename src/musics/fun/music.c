void stop_music(ecs *world, entity playlist) {
    if (!playlist || !zox_has(playlist, MusicPlaying)) {
        zox_loge("invalid playlist in [play_music]")
        return;
    }
    byte old_index = zox_getv(playlist, MusicPlaying);
    const ordered_children musics = zox_get_ordered_children(world, playlist);
    if (old_index >= musics.length) {
        zox_loge("old_index out of bounds [%i] >= [%i]", old_index, musics.length)
        return;
    }
    zox_set(musics.value[old_index], MusicEnabled, { 0 });
    if (is_log_playlists) {
        zox_log("- playlist stopped track [%i]", old_index);
    }
}

void play_music(ecs *world, entity playlist, byte new_index) {
    if (!playlist || !zox_has(playlist, MusicPlaying)) {
        zox_loge("invalid playlist in [play_music]");
        return;
    }
    byte old_index = zox_getv(playlist, MusicPlaying);
    // set previous music off and new one on
    const ordered_children musics = zox_get_ordered_children(world, playlist);
    if (new_index >= musics.length) {
        zox_loge("new_index out of bounds [%i] >= [%i]", new_index, musics.length);
        return;
    }
    zox_set(musics.value[old_index], MusicEnabled, { 0 });
    zox_set(musics.value[new_index], MusicEnabled, { 1 });
    zox_set(playlist, MusicPlaying, { new_index });
    if (is_log_playlists) {
        zox_log("+ playlist playing new track [%i] -> [%i]",
            old_index,
            new_index);
    }
}

void add_music(ecs *world, entity playlist, entity music) {
    if (!playlist) {
        zox_loge("cannot add music to null playlist");
        return;
    }
    zox_set_parent(world, music, playlist);
}

// Fades from the music holder is playing to music, over music_fade_seconds (music_fade_system)
//  - holder is the game, it plays its menu music in the menus and the realm's music in game
void crossfade_music(
    ecs* world,
    entity holder,
    entity music)
{
    if (!zox_valid(holder)) {
        return;
    }
    const entity old = zox_get_link(world, holder, MusicPlayingLink);
    if (old == music) {
        return;
    }
    if (zox_valid(old) && zox_has(old, MusicVolumeTarget)) {
        zox_setv(old, MusicVolumeTarget, 0);
    }
    if (!zox_valid(music)) {
        zox_set_link(world, holder, MusicPlayingLink, 0);
        return;
    }
    // NOTE: a music spawned this frame has no components yet (deferred), so no zox_has checks
    const byte is_playing = zox_has(music, MusicEnabled) && zox_getv(music, MusicEnabled);
    if (!is_playing) {
        zox_setv(music, MusicVolume, 0);
        zox_setv(music, MusicEnabled, 1);
    }
    zox_setv(music, MusicVolumeTarget, 1);
    zox_set_link(world, holder, MusicPlayingLink, music);
}

// strikes up a music at once, from its start, over the old one fading: a battle's
void strike_music(ecs* world, entity holder, entity music) {
    if (!zox_valid(music) || zox_get_link(world, holder, MusicPlayingLink) == music) {
        return;
    }
    if (!zox_getv(music, MusicEnabled)) {
        zox_setv(music, MusicTime, 0);
        zox_setv(music, MusicNote, 0);
    }
    crossfade_music(world, holder, music);
    zox_setv(music, MusicVolume, 1);
}

// a seed for the menu theme, a new one each boot and each return to the menu
static inline uint menu_theme_seed() {
    return get_unique_time_seed() + (uint) zox_rand();
}

// the game's main menu music, a stopped menu theme is composed anew (music_generate_system) as it fades in
void play_menu_music(ecs* world, entity game) {
    const entity music = zox_get_link(world, game, MenuMusicLink);
    if (zox_valid(music) && zox_has(music, MenuTheme) && !zox_getv(music, MusicEnabled)) {
        zox_setv(music, Seed, menu_theme_seed());
        zox_add(music, Generate);
    }
    crossfade_music(world, game, music);
}

// The main menu's music on its holder (the game): the synth theme (compose_menu_theme), a new one each boot, or the
//  imported song (res/music, make convert) with menu_music_from_file; it crossfades with the realm's music
entity spawn_menu_music_on(ecs* world, entity holder) {
    entity music = menu_music_from_file ? load_music_file(world, prefab_music_file, prefab_note, music_file_path) : 0;
    if (!music) {
        music = spawn_music_generated(world, prefab_music_generated, menu_theme_seed(), instrument_synth_lead, 0);
        zox_add(music, MenuTheme);
    }
    zox_set_parent(world, music, holder);
    zox_set_link(world, holder, MenuMusicLink, music);
    // the link above is deferred, so crossfades to the music itself
    crossfade_music(world, holder, music);
    return music;
}

// a track of the realm's music (its first playlist's, fun/styles.c), its first if it has no such track
entity get_realm_track(ecs* world, entity realm, byte track) {
    const entity playlist = zox_get_child_by_id(world, realm, zox_id(Playlist));
    if (!zox_valid(playlist)) {
        zox_loge("[get_realm_track] realm [%s] has no playlist", zox_getn(realm));
        return 0;
    }
    const ordered_children musics = zox_get_ordered_children(world, playlist);
    return musics.length ? musics.value[track < musics.length ? track : 0] : 0;
}

// the realm's overworld music
void play_realm_music(ecs* world, entity realm) {
    crossfade_music(world, zox_get_link(world, realm, GameLink), get_realm_track(world, realm, 0));
}

// holds a music where it is, the notes sounding too, or lets it go on
void music_pause(ecs* world, entity music, byte paused) {
    zox_setv(music, MusicEnabled, !paused);
    entity_array_d* sounds = zox_linked_collect(world, MusicSoundLink, music);
    for (size_t i = 0; i < sounds->size; i++) {
        zox_set_tag(sounds->data[i], SoundPaused, paused);
    }
    dispose_entity_array_d(sounds);
}

// off and back at its start, the notes sounding ease out
void music_stop(ecs* world, entity music) {
    zox_setv(music, MusicEnabled, 0);
    zox_setv(music, MusicTime, 0);
    zox_setv(music, MusicNote, 0);
    entity_array_d* sounds = zox_linked_collect(world, MusicSoundLink, music);
    for (size_t i = 0; i < sounds->size; i++) {
        zox_add(sounds->data[i], SoundPaused);
        zox_setv(sounds->data[i], DestroyInTime, music_stop_seconds);
    }
    dispose_entity_array_d(sounds);
}

// plays music from where it is in place of what holder plays (the editor's), which waits where it is (MusicReturnLink)
void music_solo(ecs* world, entity holder, entity music) {
    const entity playing = zox_valid(holder) ? zox_get_link(world, holder, MusicPlayingLink) : 0;
    if (zox_valid(playing) && playing != music) {
        music_pause(world, playing, 1);
        // solo itself: what it would give back is this one's to
        const entity returns = zox_get_link(world, playing, MusicReturnLink);
        if (returns) {
            zox_set_link(world, playing, MusicReturnLink, 0);
        }
        zox_set_link(world, music, MusicReturnLink, returns == music ? 0 : returns ? returns : playing);
    }
    if (zox_valid(holder)) {
        zox_set_link(world, holder, MusicPlayingLink, music);
    }
    zox_setv(music, MusicVolume, 1);
    zox_setv(music, MusicVolumeTarget, 1);
    music_pause(world, music, 0);
}

// solo over: it stops and what it played in place of goes on; the holder's own just goes on
void music_solo_end(ecs* world, entity music) {
    entity holder = 0;
    zox_each_linked(world, MusicPlayingLink, music, e) {
        holder = e;
    }
    const entity returns = zox_get_link(world, music, MusicReturnLink);
    if (!returns && holder) {
        music_pause(world, music, 0);
        return;
    }
    music_stop(world, music);
    if (!zox_valid(returns)) {
        return;
    }
    zox_set_link(world, music, MusicReturnLink, 0);
    if (holder) {
        zox_set_link(world, holder, MusicPlayingLink, returns);
        music_pause(world, returns, 0);
    } else if (!zox_getv(returns, MusicEnabled)) {
        music_stop(world, returns);     // the game moved on to another
    }
}
