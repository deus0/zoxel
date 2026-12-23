zox_tag(Note);
zoxc_double(NoteStart);     // seconds from its music's start
zox_tag(Music);
zox_tag(Looping);
zoxc_uint(MusicNote);        // the next note to play
zoxc_byte(MusicEnabled);
zoxc_double(MusicLength);    // seconds, then it loops (0: when its last note ends)
zoxc_double(MusicTime);      // the playhead, seconds from its start
zoxc_double(MusicSpeed);     // seconds per step, its tempo
zoxc_byte(MusicStyle);       // what it's composed from (song_styles, dat/song_styles.c)
zoxc_byte(MusicCalm);        // composed calmer than its style: 0 not, up to song_calm_max (compose_song)
// crossfading: the volume eases to its target, and switches the music off once it's silent
zoxc_float(MusicVolume);
zoxc_float(MusicVolumeTarget);
zox_tag(MusicSound);        // a note playing, it fades with its music
zox_tag(MusicSoundLink);    // and that music
zox_tag(MusicPlayingLink);  // holder (the game) -> the music it's playing
zox_tag(MusicReturnLink);   // music played solo -> what its holder played, waiting (music_solo)
zox_tag(MenuMusicLink);     // game -> its main menu music (the realm's music plays in game)
zox_tag(MenuTheme);         // composed as the menu theme (fun/theme.c), not a realm song
// playlist: its musics are its ordered children, track 0 first
zox_tag(Playlist);
zox_tag(GeneratePlaylists);  // a realm's playlists to make: its work
zoxc_byte(PlaylistEnabled);
zoxc_byte(MusicPlaying);
// playlist mode
zoxc_byte(PlaylistMode);
// zoxc_arrayd(MusicData, int);

void zox_components_musics(ecs* world) {
    // Notes
    zoxd_tag(Note);
    zoxd_double(NoteStart);
    zoxd_tag(Music);
    zoxd_tag(Looping);
    // Music
    zoxd_uint(MusicNote);
    zoxd_byte(MusicEnabled);
    zoxd_double(MusicTime);
    zoxd_double(MusicSpeed);
    zoxd_byte(MusicStyle);
    zoxd_byte(MusicCalm);
    zoxd_double(MusicLength);
    zoxd_float(MusicVolume);
    zoxd_float(MusicVolumeTarget);
    zoxd_tag(MusicSound);
    zoxd_nf_link(MusicSoundLink);
    zoxd_nf_link(MusicPlayingLink);
    zoxd_nf_link(MusicReturnLink);
    zoxd_nf_link(MenuMusicLink);
    zoxd_tag(MenuTheme);
    // playlist
    zoxd_tag(Playlist);
    zoxd_tag_event(GeneratePlaylists);
    zoxd_byte(PlaylistEnabled);
    zoxd_byte(MusicPlaying);
    // realm
    zoxd_byte(PlaylistMode);
}
