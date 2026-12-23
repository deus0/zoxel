#include "play.c"
#include "generate.c"
#include "instruments.c"

void zox_systems_music(ecs* world) {
    zox_system_1(
        music_generate_system,
        zoxp_spawn,
        [in] core.Seed,
        [in] sounds.InstrumentType,
        [in] musics.MusicStyle,
        [out] musics.MusicSpeed,
        [none] musics.Music,
        [none] core.Generate
    );
    zox_system_1(
        music_play_system,
        zoxp_spawn,
        [in] musics.MusicEnabled,
        [out] musics.MusicNote,
        [out] musics.MusicTime,
        [none] musics.Music
    );
    zox_system_1(
        instruments_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [none] realms.Realm,
        [none] sounds.GenerateInstruments
    );
    zox_on_add(realm_instruments_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system(
        music_fade_system,
        zoxp_update,
        [in] musics.MusicVolumeTarget,
        [out] musics.MusicVolume,
        [out] musics.MusicEnabled,
        [none] musics.Music
    );
    // after the physics barrier: the musics' volumes eased
    zox_system(
        music_sound_fade_system,
        zoxp_follow,
        [out] sounds.SoundFade,
        [none] musics.MusicSound
    );
}
