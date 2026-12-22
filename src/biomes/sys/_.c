#include "average.c"
#include "maps.c"
#include "climate_maps.c"
#include "link.c"

void zox_systems_biomes(ecs *world) {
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
    // before what sets the lods: it removes its tag, one added the same frame would go with it
    zox_system(
        region_climate_system,
        zoxp_begin,
        [in] core.SimulationLod,
        [in] blocks.BlockPosition2,
        [in] blocks.BlockSize2,
        [out] continents.TemperatureMap,
        [out] continents.HumidityMap,
        [none] regions.Region,
        [none] biomes.GenerateClimate
    );
    zox_observer(region_climate_event, EcsOnSet, [in] core.SimulationLod, [none] regions.Region);
    // multi threaded, after the tunks' biomes are linked: the sky's blend (a tween, an entity) started by its event
    //  (SkyBlendStart, Sky's observer on the main thread at the merge), so no main thread system
    zox_system(
        biome_link_system,
        zoxp_cleanup,
        [in] streaming.StreamPosition,
        [none] streaming.Streamer,
        [none] biomes.BiomeLinker,
    );
}
