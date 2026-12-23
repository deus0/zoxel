// tst: music_styles, a realm's songs are its own: a style from its seed, its two songs in it, each its own tune
//  - 40 realms use every style; a realm's songs differ, and its towns' plays fewer notes a second than its overworld's
//  - no two of 200 realms share a theme
//  - every style as loud as the first (a ballad), by a song or two of each
//  - zox_tst_listen=1 writes the songs of each style's first realm, tst/realm_<seed>_<style>.wav and .._town.wav
//  - run: bash bsh/tst.sh music_styles
#define zox_tst_styles_realms 40
#define zox_tst_styles_loud 2       // songs a style

static void zox_tst_realm_song(lint realm_seed, byte track, Song* song) {
    const byte style = realm_song_style(realm_seed);
    const lint seed = realm_song_seed(realm_seed, track);
    compose_song((uint) seed, song_style_lead(style, seed, track), style, track, song);
}

static float zox_tst_style_loudness(byte style) {
    static Song song;
    double sum = 0;
    for (int i = 0; i < zox_tst_styles_loud; i++) {
        const lint seed = seed_of(666, "loud", i);
        compose_song((uint) seed, song_style_lead(style, seed, 0), style, 0, &song);
        uint length;
        float* mix = zox_tst_mix_song(&song, 1, &length);
        sum += zox_tst_theme_rms(mix, length);
        free(mix);
    }
    return (float) (sum / zox_tst_styles_loud);
}

// every realm its own tune: no two of many share a theme, by its rhythm and steps; logs how alike realms of one style are
#define zox_tst_styles_tunes 200
static void zox_tst_music_styles_tunes(void) {
    static Song song;
    static SongMotif themes[zox_tst_styles_tunes];
    static byte styles[zox_tst_styles_tunes];
    int same = 0, rhythms = 0, pairs = 0;
    for (int i = 0; i < zox_tst_styles_tunes; i++) {
        zox_tst_realm_song(i + 1, 0, &song);
        themes[i] = song.motifs[0];
        styles[i] = song.style;
        for (int j = 0; j < i; j++) {
            same += !memcmp(&themes[i], &themes[j], sizeof(SongMotif));
            pairs += styles[i] == styles[j];
            rhythms += styles[i] == styles[j] && !memcmp(themes[i].onset, themes[j].onset, sizeof(themes[i].onset));
        }
    }
    zox_log("[tst] [%i] realms: [%i] pairs share a theme, [%i] of [%i] pairs in one style share its rhythm", zox_tst_styles_tunes,
        same, rhythms, pairs);
    zox_tst_check(!same, "[%i] pairs of realms share a theme", same);
}

static void zox_tst_music_styles_check(ecs* world) {
    (void) world;
    static Song song, town;
    int used[song_styles_count] = { 0 };
    for (lint seed = 1; seed <= zox_tst_styles_realms; seed++) {
        zox_tst_realm_song(seed, 0, &song);
        zox_tst_realm_song(seed, 1, &town);
        used[song.style]++;
        zox_tst_check(song.style == town.style, "realm [%i]'s town is another style", (int) seed);
        zox_tst_check(memcmp(song.motifs, town.motifs, sizeof(song.motifs)), "realm [%i]'s songs share their tunes", (int) seed);
        const float busy = song.events_count / song.seconds, calm = town.events_count / town.seconds;
        zox_tst_check(calm < busy, "realm [%i] [%s]: its town plays [%.1f] notes a second, its overworld [%.1f]", (int) seed,
            song_styles[song.style].name, calm, busy);
    }
    zox_tst_music_styles_tunes();
    const float ballad = zox_tst_style_loudness(0);
    for (byte style = 0; style < song_styles_count; style++) {
        const float ratio = zox_tst_style_loudness(style) / ballad;
        zox_log("[tst] [%s]: [%i] of [%i] realms, [%.2fx] as loud as a ballad", song_styles[style].name, used[style],
            zox_tst_styles_realms, ratio);
        zox_tst_check(used[style] > 0, "no realm plays a [%s]", song_styles[style].name);
        zox_tst_check(ratio > 0.8f && ratio < 1.25f, "a [%s] is [%.2fx] as loud as a ballad", song_styles[style].name, ratio);
    }
    const char* listen = getenv("zox_tst_listen");
    memset(used, 0, sizeof(used));
    for (lint seed = 1; listen && listen[0] == '1' && seed <= zox_tst_styles_realms; seed++) {
        for (byte track = 0, first = !used[realm_song_style(seed)]++; first && track < 2; track++) {
            zox_tst_realm_song(seed, track, &song);
            char name[64];
            snprintf(name, sizeof(name), "realm_%i_%s%s.wav", (int) seed, song_styles[song.style].name, track ? "_town" : "");
            zox_tst_render_song(&song, zox_tst_path(name));
        }
    }
}
