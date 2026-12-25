// tst: music_battle, a realm's battle song: its own, and nothing like its overworld's
//  - 40 realms use every battle style, no two share a tune
//  - it starts on a drum, is never quiet for longer than a beat, over its loop too, and plays twice as many notes a
//      second as the realm's overworld song; its tunes in its key, drums aside
//  - every battle style is a little louder than a ballad, by one song of each
//  - zox_tst_listen=1 writes the battle songs of each style's first realms, tst/battle_<style>_<seed>.wav
//  - run: bash bsh/tst.sh music_battle
#define zox_tst_battle_realms 40
#define zox_tst_battle_listened 1   // songs a style, made into sound: most of its time

static void zox_tst_battle_song(lint realm_seed, Song* song) {
    const byte style = realm_battle_style(realm_seed);
    const lint seed = realm_song_seed(realm_seed, song_track_battle);
    compose_song((uint) seed, song_style_lead(style, seed, 0), style, 0, song);
}

// the longest between two notes' starts, its end to its start again too
static float zox_tst_battle_quiet(const Song* song) {
    float longest = song->events[0].start + song->seconds - song->events[song->events_count - 1].start;
    for (uint i = 1; i < song->events_count; i++) {
        longest = fmaxf(longest, song->events[i].start - song->events[i - 1].start);
    }
    return longest;
}

static void zox_tst_music_battle_check(ecs* world) {
    (void) world;
    static Song song, calm;
    static SongMotif tunes[zox_tst_battle_realms][song_max_motifs];
    int used[song_battle_styles_count] = { 0 };
    float loudness[song_battle_styles_count] = { 0 };
    const char* listen = getenv("zox_tst_listen");
    const float ballad = zox_tst_style_loudness(0);
    for (int i = 0; i < zox_tst_battle_realms; i++) {
        const lint seed = i + 1;
        zox_tst_battle_song(seed, &song);
        zox_tst_realm_song(seed, 0, &calm);
        const char* name = song_styles[song.style].name;
        const byte style = song.style - song_styles_count;
        int drums = 0, out_of_key = 0;
        for (uint e = 0; e < song.events_count; e++) {
            const byte is_drum = song.events[e].voice == song_voice_drums;
            drums += is_drum;
            out_of_key += !is_drum && !song_in_key(&song, song.events[e].note);
        }
        memcpy(tunes[i], song.motifs, sizeof(song.motifs));
        for (int j = 0; j < i; j++) {
            zox_tst_check(memcmp(tunes[i], tunes[j], sizeof(song.motifs)), "realms [%i] and [%i] share a battle", i + 1, j + 1);
        }
        const float notes = song.events_count / song.seconds, others = calm.events_count / calm.seconds;
        const float quiet = zox_tst_battle_quiet(&song);
        zox_tst_check(song.events_count < song_max_events, "a [%s] has more notes than a song holds", name);
        zox_tst_check(drums && song.events[0].start == 0, "realm [%i]'s [%s] starts late or with no drums", i + 1, name);
        zox_tst_check(!out_of_key, "realm [%i]'s [%s] has [%i] notes out of its key", i + 1, name, out_of_key);
        zox_tst_check(quiet < song.step_seconds * 2.2f, "realm [%i]'s [%s] is quiet for [%.2fs]", i + 1, name, quiet);
        zox_tst_check(notes > others * 2, "realm [%i]'s [%s] plays [%.1f] notes a second, its overworld [%.1f]", i + 1, name,
            notes, others);
        if (used[style]++ < zox_tst_battle_listened) {
            uint length;
            float* mix = zox_tst_mix_song(&song, 1, &length);
            loudness[style] += (float) zox_tst_theme_rms(mix, length) / zox_tst_battle_listened / ballad;
            zox_log("[tst] realm [%i]: [%s] of [%.0fs], [%.0f] beats a minute, [%u] notes, [%.1f] a second to [%.1f], lead [%s]",
                i + 1, name, song.seconds, 30 / song.step_seconds, song.events_count, notes, others,
                instruments[song.theme_lead].name);
            if (listen && listen[0] == '1') {
                char path[64];
                snprintf(path, sizeof(path), "battle_%s_%i.wav", name, i + 1);
                zox_tst_write_song(mix, length, zox_tst_path(path));
            }
            free(mix);
        }
    }
    for (byte style = 0; style < song_battle_styles_count; style++) {
        const char* name = song_styles[song_styles_count + style].name;
        zox_log("[tst] [%s]: [%i] of [%i] realms, [%.2fx] as loud as a ballad", name, used[style], zox_tst_battle_realms, loudness[style]);
        zox_tst_check(used[style] > 0, "no realm fights to a [%s]", name);
        zox_tst_check(loudness[style] > 1.05f && loudness[style] < 1.5f, "a [%s] is [%.2fx] as loud as a ballad", name, loudness[style]);
    }
}
