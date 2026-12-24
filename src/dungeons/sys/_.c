#include "expand.c"
#include "spawn.c"
#include "chunks.c"
#include "in_dungeon.c"
#include "map_marker.c"

void zox_systems_dungeons(ecs* world) {
    // Spawns new blocks
    zox_system_1(
        dungeon_block_system,
        zoxp_spawn, // zoxp_queue_add,
        [in] timing.TimerState,
        [in] DungeonWallType,
        [none] blocks.BlockDungeon
    );
    // A region has many dungeons, each spawned with its layout (main thread: it spawns them)
    zox_system_1(
        dungeons_spawn_system,
        zoxp_spawn,
        [in] core.Seed,
        [in] blocks.BlockPosition2,
        [in] blocks.BlockSize2,
        [out] core.GenerateCounter,
        [none] regions.Region,
        [none] dungeons.GenerateDungeons,
        [none] !towns.GenerateTowns     // apart from its towns (and mountains, placed before them)
    );
    zox_on_add(region_dungeons_generate_event, [out] core.GenerateCounter, [none] regions.Region, [none] core.Generating);
    // Carves them into chunks as they generate, after towns (towns/sys/walls.c), before their light
    zox_system(
        dungeon_chunk_system,
        zoxp_octree_write,
        [in] chunks.NodeDepth,
        [in] chunks3.ChunkPosition,
        [out] core.GenerateCounter,
        [out] chunks3.VoxelNode,
        [out] ?chunks3.BlockDatas,
        [none] voxel_terrains.TerrainChunk,
        [none] dungeons.GenerateDungeons,
        [none] !towns.GenerateTowns
    );
    zox_on_add(chunk_dungeons_generate_event, [out] core.GenerateCounter, [none] voxel_terrains.TerrainChunk,
        [none] !saves.Loaded, [none] core.Generating);
    zox_filter(dungeons, [in] dungeons.DungeonBoundsMin, [in] dungeons.DungeonBoundsMax, [none] dungeons.Dungeon);
    zox_system_ctx_1(
        in_dungeon_system,
        zoxp_spawn,
        dungeons,
        [in] transforms3.Position3D,
        [none] players.PlayerCharacter
    );
    zox_filter(places, [in] blocks.BlockPosition2, [none] dungeons.Dungeon);
    zox_system_ctx_1(
        map_dungeon_marker_system,
        zoxp_spawn,
        places,
        [in] layouts.LayoutSize,
        [in] rendering.TextureSize,
        [none] maps.MapView
    );
}
