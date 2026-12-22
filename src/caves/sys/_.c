#include "spawn.c"
#include "chunks.c"

void zox_systems_caves(ecs* world) {
    // the last of a region's work: its mouths keep apart from what the later modules place
    zox_system_1(
        caves_spawn_system,
        zoxp_spawn,
        [in] core.Seed,
        [in] blocks.BlockPosition2,
        [in] blocks.BlockSize2,
        [out] core.GenerateCounter,
        [none] regions.Region,
        [none] caves.GenerateCaves
    );
    zox_on_add(region_caves_generate_event, [out] core.GenerateCounter, [none] regions.Region, [none] core.Generating);
    zox_system(
        cave_chunk_system,
        zoxp_octree_write,
        [in] chunks.NodeDepth,
        [in] chunks3.ChunkPosition,
        [out] core.GenerateCounter,
        [out] chunks3.VoxelNode,
        [none] voxel_terrains.TerrainChunk,
        [none] caves.GenerateCaves,
        [none] !heights.GenerateLandfill
    );
    zox_on_add(chunk_caves_generate_event, [out] core.GenerateCounter, [none] voxel_terrains.TerrainChunk,
        [none] !saves.Loaded, [none] core.Generating);
}
