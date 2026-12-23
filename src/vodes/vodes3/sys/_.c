#include "removed.c"
#include "despawn.c"
#include "spawn.c"
#include "spawn_events.c"
#include "lods.c"
#include "block_damage.c"
#include "block_crack.c"
#include "smash.c"
#include "can.c"
#include "settings.c"
#include "lights.c"
#include "animate.c"

void zox_systems_vodes3(ecs* world) {
    zox_system(
        block_spawned_reset_system,
        zoxp_reset,
        [none] vodes3.BlockSpawned
    );
    // a block handed between its chunk and its crack vox without a gap (sys/block_crack.c)
    zox_system(
        block_crack_shown_system,
        zoxp_update,
        [in] rendering.MeshRenderCount,
        [in] models.ModelFrame,
        [none] textures.VoxCracks,
        [none] !chunks3.VoxelNodeDirty,
        [none] !rendering.MeshDirty,
        [none] !core.Busy,
    );
    zox_system(
        block_crack_handoff_system,
        zoxp_update,
        [out] core.Busy,
        [none] textures.VoxCracks,
    );
    zox_system(
        vode_animate_system,
        zoxp_update,
        [in] blocks.VoxelLocalPosition,
        [in] rendering.RenderDepth,
        [in] blocks.BlockIndex,
        [none] models.ModelAnimated,
        [none] rendering.RendererInstance,
    );
    // NOTE: Writes to VoxelNode
    zox_system(
        vodes_despawn_system,
        zoxp_octree_write,
        [in] rendering.RenderDepth,
        [out] chunks3.VoxelNode,
        [none] chunks3.BlocksSpawned,
        [none] vodes3.DespawnVodes,
        [none] !vodes.CanVodes,
    );
    // NOTE: Writes to VoxelNode
    zox_system(
        vodes_remove_system,
        zoxp_octree_write,
        [out] chunks3.VoxelNode,
        [none] chunks3.BlocksSpawned,
        [none] chunks3.VoxelNodePostDirty,
    );
    zox_system(
        vodes_lod_system,
        zoxp_update,
        [in] rendering.RenderDistance,
        [in] chunks3.VoxelNode,
        [none] chunks3.BlocksSpawned,
        [none] vodes3.UpdateVodesLod
    );
    zox_observer(vodes_distance_event, EcsOnSet, [in] rendering.RenderDistance);
    zox_system(
        can_have_vodes_system,
        zoxp_update,
        [in] rendering.RenderDepth,
        [in] chunks3.ChunkLodDirty,
        [none] voxel_terrains.TerrainChunk,
    );
    zox_system_1(
        vodes_spawn_system,
        zoxp_spawn, // zoxp_octree_write, // zoxp_spawn,
        [in] chunks.NodeDepth,
        [in] rendering.RenderDistance,
        [in] transforms3.Position3D,
        [in] chunks3.ChunkPosition,
        [out] chunks3.VoxelNode,
        [none] voxel_terrains.TerrainChunk,
        [none] vodes.CanVodes,
    );
    zox_system_1(
        block_damage_queue_system,
        zoxp_spawn,
        [in] chunks3.ChunkPosition,
        [in] chunks3.VoxelNode,
        [in] chunks.NodeDepth,
        [out] blocks.BlockDamageQueue,
        [none] chunks3.Chunk3
    );
    zox_system(
        block_vox_lights_system,
        zoxp_update,
        [in] chunks3.ChunkNeighbors,
        [none] voxel_terrains.TerrainChunk,
        [none] lights3.LightOctreeUpdate,
    );
    // smashable blocks (sys/smash.c)
    zox_system(
        smash_show_system,
        zoxp_update,
        [in] rendering.MeshRenderCount,
        [in] models.ModelFrame,
        [in] models.ModelFrameTarget,
        [none] models.VoxGaps,
    );
    zox_system_1(
        smash_chips_system,
        zoxp_spawn,
        [in] models.ModelFrame,
        [in] textures.VoxCracks,
        [in] transforms3.Position3D,
        [in] transforms3.Rotation3D,
        [in] blocks.BlockScale,
        [in] chunks.NodeDepth,
        [out] vodes3.SmashChips,
        [none] models.VoxGaps,
    );
    zox_system_1(
        smash_break_system,
        zoxp_spawn,
        [none] vodes3.SmashBreak,
    );
    zox_system(
        smash_piece_system,
        zoxp_update,
        [in] rendering.MeshRenderCount,
        [in] timing.DestroyInTime,
        [out] transforms.Scale1,
        [none] vodes3.SmashPiece,
    );
    // its settings: spawned on the app, applied when one changes (needs prefab_app)
    vodes_settings_events(world);
}
