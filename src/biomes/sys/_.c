#include "colors.c"
#include "blocks.c"
#include "average.c"
#include "maps.c"
#include "link.c"

void zox_systems_biomes(ecs *world) {
    zox_system(
        biome_blocks_dirty_system,
        zoxp_update,
        [in] core.Generate,
        [none] biomes.Biome
    );
    // Move to Biomes
    // NOTE: Generates biome map before height maps
    zox_system(
        biome_map_system,
        zoxp_update,
        [in] tunks.TunkLod,
        [in] tunks.TunkPosition,
        [out] core.GenerateCounter,
        [out] tunks.BiomeMap,
        [none] tunks.Tunk,
        [none] biomes.GenerateBiomes
    );
    zox_on_add(tunk_biomes_generate_event, [out] core.GenerateCounter, [none] tunks.Tunk, [none] core.Generating);
    // multi threaded, after the tunks' biomes are linked: the sky's blend (a tween, an entity) started by its event
    //  (SkyBlendStart, weathers' observer on the main thread at the merge), so no main thread system
    zox_system(
        biome_link_system,
        zoxp_cleanup,
        [in] streaming.StreamDirty,
        [in] streaming.StreamPosition,
        [none] streaming.Streamer,
        [none] biomes.BiomeLinker,
    );
}
