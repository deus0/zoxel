#include "states.c"
#include "optimize.c"
#include "queue.c"
// voxes
#include "grow_bounds3.c"
#include "clone.c"
#include "combine.c"
#include "find_neighbor.c"
#include "block_scale.c"
#include "entities_lod.c"
#include "move_bounds.c"

void zox_systems_chunks3(ecs *world) {
    // NOTE: Writes to VoxelNode
    zox_system(
        clone_vox_system,
        zoxp_octree_write,
        [out] CloneVox,
        [out] chunks3.VoxelNode,
        [out] chunks.NodeDepth,
        [out] blocks.BlockScale,
        [out] chunks3.ChunkSize,
        [out] colorz.ColorRGBs,
        [none] chunks3.Chunk3,
    );
    zox_system(
        combine_vox_system,
        zoxp_octree_write,
        [in] chunks3.CombineList,
        [in] chunks3.CombinePositions,
        [out] chunks3.ChunkSize,
        [out] chunks.NodeDepth,
        [out] rendering.RenderDepth,
        [out] chunks3.VoxelNode,
        [out] colorz.ColorRGBs,
        [none] chunks3.Chunk3,
        [none] chunks3.CombineVox
    );
    zox_system(
        chunk_neighbors_system,
        zoxp_update,
        [in] chunks3.ChunkPosition,
        [out] chunks3.ChunkNeighbors,
        [none] chunks3.Chunk3,
        [none] chunks.FindNeighbors,
    );
    // NOTE: Syncs Terrain Chunk Scales
    zox_system(
        block_scale_system,
        zoxp_update,
        [in] rendering.RenderDepth,
        [out] blocks.BlockScale,
        [none] chunks3.Chunk3,
        [none] chunks3.UpdateBlockScale
    );
    zox_system(
        chunk_entities_lod_system,
        zoxp_update,
        [in] rendering.RenderDistance,
        [in] chunks3.ChunkEntities,
        [none] chunks3.Chunk3,
        [none] chunks3.UpdateEntitiesLod
    );
    zox_observer(chunk_entities_distance_event, EcsOnSet, [in] rendering.RenderDistance);
    zox_system(
        voxel_octree_optimize_system,
        zoxp_octree_write,
        [out] chunks3.VoxelNode,
        [out] chunks3.VoxelNodeLock,
        [none] chunks3.Chunk3,
        [none] chunks3.VoxelNodePostDirty,
    );
    zox_system(
        voxel_node_dirty_system,
        zoxp_remove,
        [none] chunks3.Chunk3,
        [none] chunks3.VoxelNodeDirty,
    );
    zox_system(
        post_voxel_node_dirty_system,
        zoxp_remove,
        [none] chunks3.Chunk3,
        [none] chunks3.VoxelNodePostDirty,
    );
    zox_system(
        voxel_node_update_system,
        zoxp_remove,
        [none] chunks3.Chunk3,
        [none] chunks3.ChunkUpdate,
    );
    zox_system(
        voxel_update_queue_system,
        zoxp_octree_write,
        [in] chunks.NodeDepth,
        [out] chunks3.VoxelNodeQueue,
        [out] chunks3.VoxelNode,
        [out] chunks3.VoxelNodeLock,
        [out] ?chunks3.BlockDatas,
        [out] ?chunks3.ActiveOctree,
        [out] ?chunks3.ChunkEditSides,
        [none] chunks3.Chunk3,
    );
}
