// Songs from seeds: a realm's share one style from its seed, each song its own seed and lead
//  - its playlist's tracks (get_realm_track): 0 the overworld's, song_track_battle its battles', in a style of theirs
//  - a place in it (a town) has a song of its own, its child, from the place's seed
//  - calm ones slower and sparser (compose_song)
#define song_track_battle 1

byte realm_song_style(lint realm_seed) {
    return seed_of(realm_seed, "music style", 0) % song_styles_count;
}

// its battles' style
byte realm_battle_style(lint realm_seed) {
    return song_styles_count + seed_of(realm_seed, "battle style", 0) % song_battle_styles_count;
}

// the instrument a song's theme is played by
byte song_style_lead(byte style, lint seed, byte calm) {
    uint rng = (uint) seed_of(seed, "lead", 0);
    return song_pick(&rng, calm ? song_styles[style].calm_leads : song_styles[style].leads);
}

lint realm_song_seed(lint realm_seed, byte track) {
    return seed_of(realm_seed, "music", track);
}

static entity spawn_style_song(ecs* world, entity parent, byte style, lint seed, byte calm) {
    const entity e = spawn_music_generated(world, prefab_music_generated, seed, song_style_lead(style, seed, calm), style);
    zox_set(e, MusicCalm, { calm });
    add_music(world, parent, e);
    return e;
}

// one of a realm's songs, its playlist's next track
entity spawn_realm_song(ecs* world, entity playlist, lint realm_seed, byte track, byte calm) {
    return spawn_style_song(world, playlist, realm_song_style(realm_seed), realm_song_seed(realm_seed, track), calm);
}

// a realm's battle song, its playlist's next track
entity spawn_battle_song(ecs* world, entity playlist, lint realm_seed) {
    return spawn_style_song(world, playlist, realm_battle_style(realm_seed), realm_song_seed(realm_seed, song_track_battle), 0);
}

// a place's own song in its realm's style, made the first time it's asked for: it lasts as long as the place
entity place_song(ecs* world, entity place, lint realm_seed, byte calm) {
    const entity song = zox_get_child_by_id(world, place, zox_id(Music));
    return song ? song : spawn_style_song(world, place, realm_song_style(realm_seed),
        realm_song_seed(zox_getv(place, Seed), 0), calm);
}
