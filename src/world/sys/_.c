#include "biomes.c"
#include "solar.c"
#include "music.c"

void zox_systems_zoxel_world(ecs* world) {
    zox_system_1(
        biomes_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [in] core.Seed,
        [in] blocks.BlockLinks,
        [out] biomes.BiomeLinks,
        [none] realms.Realm,
        [none] biomes.GenerateBiomes,
        [none] !blocks.GenerateBlocks,
        [none] !blocks.BlocksDirty
    );
    zox_on_add(realm_biomes_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        solar_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [in] core.Seed,
        [none] realms.Realm,
        [none] sky.GenerateSuns
    );
    zox_on_add(realm_suns_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        music_realm_spawn_system,
        zoxp_spawn,
        [in] core.Seed,
        [out] core.GenerateCounter,
        [none] realms.Realm,
        [none] musics.GeneratePlaylists
    );
    zox_on_add(realm_music_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
}
