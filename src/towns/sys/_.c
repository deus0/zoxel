#include "spawn.c"
#include "maps.c"
#include "walls.c"
#include "homes.c"
#include "portals.c"
#include "roads.c"
#include "in_town.c"
#include "map_marker.c"

void zox_systems_towns(ecs* world) {
    zox_system(
        town_map_system,
        zoxp_update,
        [in] tunks.TunkLod,
        [in] tunks.TunkPosition,
        [in] tunks.BiomeMap,
        [out] core.GenerateCounter,
        [out] tunks.HeightMap,
        [out] vegetation.VegetationMap,
        [out] towns.TownMap,
        [none] tunks.Tunk,
        [none] towns.GenerateTowns,
        [none] !mountains.GenerateMountains     // drawn over its mountains (and its heights and vegetation before them)
    );
    zox_on_add(tunk_towns_generate_event, [out] core.GenerateCounter, [none] tunks.Tunk, [none] core.Generating);
    zox_system(
        town_walls_system,
        zoxp_octree_write,
        [in] chunks.NodeDepth,
        [in] chunks3.ChunkPosition,
        [out] core.GenerateCounter,
        [out] chunks3.VoxelNode,
        [out] ?chunks3.BlockDatas,
        [none] voxel_terrains.TerrainChunk,
        [none] towns.GenerateTowns,
        [none] !vegetation.GenerateVegetation
    );
    zox_on_add(chunk_towns_generate_event, [out] core.GenerateCounter, [none] voxel_terrains.TerrainChunk,
        [none] !saves.Loaded, [none] core.Generating);
    zox_system_1(
        region_towns_system,
        zoxp_spawn,
        [in] core.Seed,
        [in] blocks.BlockPosition2,
        [in] blocks.BlockSize2,
        [out] core.GenerateCounter,
        [none] regions.Region,
        [none] towns.GenerateTowns,
        [none] !mountains.GenerateMountains    // its towns keep out of its mountains, placed first
    );
    zox_on_add(region_towns_generate_event, [out] core.GenerateCounter, [none] regions.Region, [none] core.Generating);
    zox_system_1(
        homes_spawn_system,
        zoxp_spawn,
        [in] core.Seed,
        [in] blocks.BlockPosition2,
        [in] towns.TownSize,
        [out] towns.GenerateTown,
        [none] towns.Town
    );
    zox_system(
        town_roads_system,
        zoxp_update,
        [in] blocks.BlockPosition2,
        [in] towns.TownSize,
        [in] towns.WallThickness,
        [in] towns.TownGateSide,
        [in] towns.TownGateAt,
        [in] core.Seed,
        [out] towns.GenerateTown,
        [out] towns.RoadSegments,
        [out] towns.StreetLamps,
        [none] towns.Town
    );
    zox_filter(
        town_portal_cameras,
        [in] transforms3.Position3D,
        [in] streaming.StreamerLevel,
        [none] streaming.Streamer,
        [none] cameras.Camera3
    );
    // main thread: it spawns
    zox_system_ctx_1(
        town_portals_system,
        zoxp_spawn,
        town_portal_cameras,
        [in] blocks.BlockPosition2,
        [in] towns.PortalRegion,
        [none] towns.PortalHouse
    );
    zox_system_1(
        in_town_system,
        zoxp_spawn,
        [in] transforms3.Position3D,
        [none] players.PlayerCharacter
    );
    zox_on_add(town_left_event, [none] towns.TownLeft);
    zox_filter(towns, [in] blocks.BlockPosition2, [none] towns.Town);
    zox_system_ctx_1(
        map_town_marker_system,
        zoxp_spawn,
        towns,
        [in] layouts.LayoutSize,
        [in] rendering.TextureSize,
        [none] maps.MapView
    );
    zox_filter(portal_houses, [in] blocks.BlockPosition2, [none] towns.PortalHouse);
    zox_system_ctx_1(
        map_portal_marker_system,
        zoxp_spawn,
        portal_houses,
        [in] layouts.LayoutSize,
        [in] rendering.TextureSize,
        [none] maps.MapView
    );
}
