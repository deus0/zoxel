// tst: music_instruments, music's notes made from instrument entities' base sounds sound as the old generated ones
//  - a realm spawns its instruments as it generates (instruments_realm_spawn_system), its children
//  - every note of 80 realm songs (theirs and their towns', every style's leads) and 20 menu themes, as long as they're played:
//      its pitch and level against the same note by its instrument's function (zox_tst_compare_notes, sounds/tst)
//  - run: bash bsh/tst.sh music_instruments
static entity zox_tst_music_instruments_realm;

byte zox_tst_music_instruments_ready(ecs* world) {
    if (!zox_tst_music_instruments_realm) {
        zox_tst_music_instruments_realm = zox_ins(world, prefab_realm);
        realm_generate_start(world, zox_tst_music_instruments_realm);
        return 0;
    }
    zox_tst_waiting = "the realm's instruments";
    return zox_valid(sound_instruments) && zox_tst_instruments_generated(world, sound_instruments);
}

static inline void zox_tst_play_song(zox_tst_played_notes* played, const Song* song) {
    for (uint i = 0; i < song->events_count; i++) {
        const SongEvent event = song->events[i];
        zox_tst_play_note(played, event.instrument, event.note, event.seconds);
    }
}

void zox_tst_music_instruments_check(ecs* world) {
    static zox_tst_played_notes played;
    static Song song;
    for (uint i = 0; i < 20; i++) {
        for (uint track = 0; track < 8; track++) {
            const byte style = (i * 2 + track / 4) % song_styles_count, calm = track % (song_calm_max + 1);
            const lint seed = realm_song_seed(i * 2 + track / 4, calm);
            compose_song((uint) seed, song_style_lead(style, seed, calm), style, calm, &song);
            zox_tst_play_song(&played, &song);
        }
        const byte battle = song_styles_count + i % song_battle_styles_count;
        compose_song(i + 1, song_style_lead(battle, i + 1, 0), battle, 0, &song);
        zox_tst_play_song(&played, &song);
        compose_menu_theme(i + 1, &song);
        zox_tst_play_song(&played, &song);
    }
    zox_tst_check(zox_get_parent(world, sound_instruments) == zox_tst_music_instruments_realm,
        "the instruments aren't the realm's children");
    zox_tst_compare_notes(world, sound_instruments, &played);
}
