// tst: music_styles, a realm's songs are its own: a style from its seed, its two songs in it, each its own tune
//  - 40 realms use every style; a town's song is another tune than its realm's and than the next town's, the same one when
//      composed again, and the calmer a town the fewer notes a second it plays, a city's fewer than the overworld's
//  - no two of 200 realms share a theme
//  - every style as loud as the first (a ballad), by slices of a song of each (within 0.06 of the whole)
//  - zox_tst_listen=1 writes the songs of each style's first realm and 3 of its towns, tst/realm_<seed>_<style>.wav
//      and .._town_calm_<1 to 3>.wav
//  - run: bash bsh/tst.sh music_styles
#define zox_tst_styles_realms 40
#define zox_tst_styles_loud 1       // songs a style, made into sound: most of its time
#define zox_tst_styles_slice 4      // seconds sounded of every zox_tst_styles_apart
#define zox_tst_styles_apart 12

// a song in a realm's style from its own seed, as spawn_realm_song and place_song spawn theirs
static void zox_tst_style_song(lint realm_seed, lint seed, byte calm, Song* song) {
    const byte style = realm_song_style(realm_seed);
    compose_song((uint) seed, song_style_lead(style, seed, calm), style, calm, song);
}

static void zox_tst_realm_song(lint realm_seed, byte track, Song* song) {
    zox_tst_style_song(realm_seed, realm_song_seed(realm_seed, track), track, song);
}

static float zox_tst_style_loudness(byte style) {
    static Song song;
    double sum = 0;
    for (int i = 0; i < zox_tst_styles_loud; i++) {
        const lint seed = seed_of(666, "loud", i);
        compose_song((uint) seed, song_style_lead(style, seed, 0), style, 0, &song);
        // slices of it, one after the other: its quiet start and end count as they do in the whole
        uint kept = 0;
        for (uint j = 0; j < song.events_count; j++) {
            SongEvent event = song.events[j];
            const int slice = (int) (event.start / zox_tst_styles_apart);
            event.start -= slice * (zox_tst_styles_apart - zox_tst_styles_slice);
            if (event.start < (slice + 1) * zox_tst_styles_slice) {
                song.events[kept++] = event;
            }
        }
        song.events_count = kept;
        song.seconds *= (float) zox_tst_styles_slice / zox_tst_styles_apart;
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
    static Song song, town, other;
    int used[song_styles_count] = { 0 };
    for (lint seed = 1; seed <= zox_tst_styles_realms; seed++) {
        zox_tst_realm_song(seed, 0, &song);
        used[song.style]++;
        float busy = song.events_count / song.seconds;
        for (byte calm = 1; calm <= song_calm_max; calm++) {
            const lint town_seed = realm_song_seed(position_seed2(seed, (int2) { calm * 100, 40 }), 0);
            zox_tst_style_song(seed, town_seed, calm, &town);
            zox_tst_style_song(seed, town_seed, calm, &other);
            zox_tst_check(!memcmp(&town, &other, sizeof(Song)), "realm [%i]'s town [%i] has another song the second time", (int) seed, calm);
            zox_tst_check(song.style == town.style, "realm [%i]'s town [%i] is another style", (int) seed, calm);
            zox_tst_check(memcmp(song.motifs, town.motifs, sizeof(song.motifs)), "realm [%i]'s town [%i] shares its tunes", (int) seed, calm);
            const lint next_seed = realm_song_seed(position_seed2(seed, (int2) { calm * 100, 240 }), 0);
            zox_tst_style_song(seed, next_seed, calm, &other);
            zox_tst_check(memcmp(other.motifs, town.motifs, sizeof(town.motifs)), "realm [%i]'s towns share their tunes", (int) seed);
            // one tune at each calm, so only its calm changes how busy it is
            zox_tst_style_song(seed, realm_song_seed(seed, 0), calm, &other);
            const float notes = other.events_count / other.seconds;
            zox_tst_check(notes < busy, "realm [%i] [%s]: calm [%i] plays [%.2f] notes a second, the livelier [%.2f]", (int) seed,
                song_styles[song.style].name, calm, notes, busy);
            busy = notes;
        }
    }
    zox_tst_music_styles_tunes();
    const float ballad = zox_tst_style_loudness(0);
    for (byte style = 0; style < song_styles_count; style++) {
        const float ratio = style ? zox_tst_style_loudness(style) / ballad : 1;     // mixing is slow, not the ballad twice
        zox_log("[tst] [%s]: [%i] of [%i] realms, [%.2fx] as loud as a ballad", song_styles[style].name, used[style],
            zox_tst_styles_realms, ratio);
        zox_tst_check(used[style] > 0, "no realm plays a [%s]", song_styles[style].name);
        zox_tst_check(ratio > 0.8f && ratio < 1.25f, "a [%s] is [%.2fx] as loud as a ballad", song_styles[style].name, ratio);
    }
    const char* listen = getenv("zox_tst_listen");
    memset(used, 0, sizeof(used));
    for (lint seed = 1; listen && listen[0] == '1' && seed <= zox_tst_styles_realms; seed++) {
        for (byte calm = 0, first = !used[realm_song_style(seed)]++; first && calm <= song_calm_max; calm++) {
            const lint place = calm ? position_seed2(seed, (int2) { calm * 100, 40 }) : seed;
            zox_tst_style_song(seed, realm_song_seed(place, 0), calm, &song);
            char name[64];
            snprintf(name, sizeof(name), "realm_%i_%s%s%.0i.wav", (int) seed, song_styles[song.style].name,
                calm ? "_town_calm_" : "", calm);
            zox_tst_render_song(&song, zox_tst_path(name));
        }
    }
}
