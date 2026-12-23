// A realm's songs: one style for them all, each its own seed and lead, all from the realm's seed
//  - tracks: 0 the overworld's, 1 its towns' (play_realm_track), calm ones slower and sparser

byte realm_song_style(lint realm_seed) {
    return seed_of(realm_seed, "music style", 0) % song_styles_count;
}

// the instrument a song's theme is played by
byte song_style_lead(byte style, lint seed, byte calm) {
    uint rng = (uint) seed_of(seed, "lead", 0);
    return song_pick(&rng, calm ? song_styles[style].calm_leads : song_styles[style].leads);
}

lint realm_song_seed(lint realm_seed, byte track) {
    return seed_of(realm_seed, "music", track);
}

// one of a realm's songs, its playlist's next track
entity spawn_realm_song(ecs* world, entity playlist, lint realm_seed, byte track, byte calm) {
    const byte style = realm_song_style(realm_seed);
    const lint seed = realm_song_seed(realm_seed, track);
    const entity e = spawn_music_generated(world, prefab_music_generated, seed, song_style_lead(style, seed, calm), style);
    if (calm) {
        zox_add(e, MusicCalm);
    }
    add_music(world, playlist, e);
    return e;
}
