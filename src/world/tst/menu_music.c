// tst: menu_music, zoxel's boot gives its game the menu music (menu_music_boot_event), playing
//  - the musics module's music_plays checks that music steps through its notes
//  - run: bash bsh/tst.sh menu_music
byte zox_tst_menu_music_ready(ecs* world) {
    zox_tst_waiting = "the game's menu music to play";
    const entity music = zox_valid(local_game) ? zox_get_link(world, local_game, MenuMusicLink) : 0;
    return zox_valid(music) && zox_getv(music, MusicEnabled);
}

void zox_tst_menu_music_check(ecs* world) {
    const entity music = zox_get_link(world, local_game, MenuMusicLink);
    zox_tst_check(local_music == music, "local_music isn't the game's menu music");
    zox_tst_check(zox_get_link(world, local_game, MusicPlayingLink) == music, "the game isn't playing its menu music");
    zox_tst_check(zox_has(music, MenuTheme) || menu_music_from_file, "the menu music isn't the menu theme");
}

