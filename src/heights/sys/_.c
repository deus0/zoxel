#include "maps.c"
#include "landfill.c"

void zox_systems_heights(ecs* world) {
    zox_system(
        height_map_system,
        zoxp_update,
        [in] tunks.TunkLod,
        [in] tunks.TunkPosition,
        [in] tunks.BiomeMap,
        [in] rendering.RenderDistance,
        [out] core.GenerateCounter,
        [out] tunks.HeightMap,
        [none] tunks.Tunk,
        [none] heights.GenerateHeights,
        [none] !biomes.GenerateBiomes
    );
    zox_on_add(tunk_heights_generate_event, [out] core.GenerateCounter, [none] tunks.Tunk, [none] core.Generating);
    zox_system(
        landfill_chunk_system,
        zoxp_octree_write,
        [in] chunks3.ChunkPosition,
        [in] rendering.RenderDistance,
        [inout] chunks.NodeDepth,
        [out] core.GenerateCounter,
        [out] chunks3.VoxelNode,
        [out] chunks3.VoxelNodeLock,
        [none] voxel_terrains.TerrainChunk,
        [none] heights.GenerateLandfill,
        [none] !core.PreInitialize,
        [none] !core.Initialize
    );
    zox_on_add(chunk_landfill_generate_event, [out] core.GenerateCounter, [none] voxel_terrains.TerrainChunk,
        [none] !saves.Loaded, [none] core.Generating);
    add_system_process_counter(world, zox_id(landfill_chunk_system));
}
