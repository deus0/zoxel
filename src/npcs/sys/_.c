#include "spawn.c"
#include "despawn.c"
#include "can_spawn.c"
#include "settings.c"
#include "population.c"
#include "items.c"
#include "ghost.c"

zoxc_system_dirty(NpcSpawnZone);

void zox_systems_characters3_terrain(ecs* world) {
    zoxd_system_dirty(NpcSpawnZone);
    zox_system_1(
        character_items_spawn_system,
        zoxp_spawn,
        [in] characters.GenerateCharacter,
        [none] characters.Character,
        [none] !saves.Loaded     // a character its journal restored has its starting gifts
    );
    zox_system(
        population_map_system,
        zoxp_update,
        [in] blocks.BlockPosition2,
        [in] blocks.BlockSize2,
        [out] core.GenerateCounter,
        [out] npcs.PopulationMap,
        [none] regions.Region,
        [none] npcs.GeneratePopulation,
        [none] !towns.GenerateTowns     // from its towns
    );
    zox_on_add(region_population_generate_event, [out] core.GenerateCounter, [none] regions.Region, [none] core.Generating);
    zox_system(
        characters_can_spawn_system,
        zoxp_update,
        [in] rendering.RenderDepth,
        [in] rendering.RenderDistance,
        [out] npcs.NpcSpawnZone,
        [none] voxel_terrains.TerrainChunk,
        [none] !npcs.NpcSpawnZoneDirty,
        [none] !npcs.NpcSpawnZoneUpdate,
    );
    zox_system(
        terrain_characters_despawn_system,
        zoxp_update,
        [in] npcs.NpcSpawnZone,
        [none] voxel_terrains.TerrainChunk,
        [none] npcs.NpcSpawnZoneUpdate,
        [none] npcs.CharactersSpawned,
    );
    zox_system(
        npc_despawn_system,
        zoxp_update,
        [none] ai.Npc,
        [none] characters.Character,
        [none] !npcs.NpcKept
    );
    // NOTE: Writes to VoxelNode
    zox_system_1(
        terrain_characters_spawn_system,
        zoxp_spawn,
        [in] npcs.NpcSpawnZone,
        [in] core.Seed,
        [in] chunks3.VoxelNode,
        [in] chunks.NodeDepth,
        [in] chunks3.ChunkNeighbors,
        [in] rendering.RenderDistance,
        [in] chunks3.ChunkPosition,
        [in] transforms3.Position3D,
        [in] blocks.BlockScale,
        [none] voxel_terrains.TerrainChunk,
        [none] !npcs.NpcSpawnZoneDirty,
        [none] !npcs.NpcSpawnZoneUpdate,
        [none] !npcs.CharactersSpawned,
    );
    zox_system(
        ghost_hover_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [in] transforms3.Bounds3D,
        [out] physics3.Velocity3D,
        [none] characters.Ghost,
        [none] !physics.DisableMovement
    );
    // its settings: spawned on the app, applied when one changes (needs prefab_app)
    npcs_settings_events(world);
}
