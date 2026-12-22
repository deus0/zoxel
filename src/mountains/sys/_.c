#include "spawn.c"
#include "maps.c"

void zox_systems_mountains(ecs* world) {
    zox_system_1(
        region_mountain_system,
        zoxp_spawn,
        [in] core.Seed,
        [in] blocks.BlockPosition2,
        [in] blocks.BlockSize2,
        [out] core.GenerateCounter,
        [none] regions.Region,
        [none] mountains.GenerateMountains
    );
    zox_on_add(region_mountains_generate_event, [out] core.GenerateCounter, [none] regions.Region, [none] core.Generating);
    zox_system(
        mountain_map_system,
        zoxp_update,
        [in] tunks.TunkLod,
        [in] tunks.TunkPosition,
        [out] core.GenerateCounter,
        [out] vegetation.VegetationMap,
        [out] tunks.HeightMap,
        [none] tunks.Tunk,
        [none] mountains.GenerateMountains,
        [none] !heights.GenerateHeights,
        [none] !vegetation.GenerateVegetation
    );
    zox_on_add(tunk_mountains_generate_event, [out] core.GenerateCounter, [none] tunks.Tunk, [none] core.Generating);
}
