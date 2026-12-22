// tst: music_instruments, music's notes made from instrument entities' base sounds sound as the old generated ones
//  - a realm at its music step spawns its instruments (instruments_realm_spawn_system), its children
//  - every note of 20 songs (both leads, the realm's and its towns') and 20 menu themes, as long as they're played:
//      its pitch and level against the same note by its instrument's function (zox_tst_compare_notes, sounds/tst)
//  - run: bash bsh/tst.sh music_instruments
static entity zox_tst_music_instruments_realm;

byte zox_tst_music_instruments_ready(ecs* world) {
    if (!zox_tst_music_instruments_realm) {
        zox_tst_music_instruments_realm = zox_ins(world, prefab_realm);
        zox_setv(zox_tst_music_instruments_realm, GenerateRealm, zox_generate_realm_music);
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
        compose_song(i ? i * 7919 : 666, instrument_soft_piano, &song);
        zox_tst_play_song(&played, &song);
        compose_song(i ? i * 7919 : 4242, instrument_flute, &song);
        zox_tst_play_song(&played, &song);
        compose_menu_theme(i + 1, &song);
        zox_tst_play_song(&played, &song);
    }
    zox_tst_check(zox_get_parent(world, sound_instruments) == zox_tst_music_instruments_realm,
        "the instruments aren't the realm's children");
    zox_tst_compare_notes(world, sound_instruments, &played);
}
