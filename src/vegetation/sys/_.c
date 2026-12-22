#include "maps.c"
#include "chunks.c"

void zox_systems_vegetation(ecs* world) {
    // NOTE: Vegetation maps need biomes and temperature maps
    zox_system(
        vegetation_map_system,
        zoxp_update,
        [in] tunks.TunkLod,
        [in] tunks.TunkPosition,
        [in] tunks.BiomeMap,
        [out] core.GenerateCounter,
        [out] vegetation.VegetationMap,
        [none] tunks.Tunk,
        [none] vegetation.GenerateVegetation,
        [none] !biomes.GenerateBiomes
    );
    zox_on_add(tunk_vegetation_generate_event, [out] core.GenerateCounter, [none] tunks.Tunk, [none] core.Generating);
    zox_system(
        vegetation_chunk3_system,
        zoxp_octree_write,
        [in] chunks.NodeDepth,
        [in] chunks3.ChunkPosition,
        [out] core.GenerateCounter,
        [out] chunks3.VoxelNode,
        [none] voxel_terrains.TerrainChunk,
        [none] vegetation.GenerateVegetation,
        [none] !heights.GenerateLandfill    // caves, once made, go between (!GenerateCaves)
    );
    zox_on_add(chunk_vegetation_generate_event, [out] core.GenerateCounter, [none] voxel_terrains.TerrainChunk,
        [none] !saves.Loaded, [none] core.Generating);
    add_system_process_counter(world, zox_id(vegetation_chunk3_system));
}
