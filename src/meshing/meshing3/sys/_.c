#include "mesh_trigger.c"
#include "sides.c"
#include "settings.c"
#include "vox_texture.c"
// colored
#include "build_colored.c"
#include "vox_lods.c"
#include "vox_gpu.c"
// textured
#include "build_textured.c"
#include "mesh_spawn.c"
#include "trigger.c"

void zox_systems_meshing3(ecs *world) {
    // a voxel its entity stops drawing: its chunk draws it again (fun/drawn.c)
    zox_observer(voxel_drawn_removed, EcsOnRemove, [in] blocks.VoxelLocalPosition, [none] meshing3.VoxelDrawn);
    zox_system(
        vox_texture_system,
        zoxp_update,
        [in] rendering.TextureSize,
        [in] textures.VoxBakeSide,
        [out] textures.TextureData,
        [none] textures.VoxTexture,
        [none] textures.GenerateVoxTexture
    );
    // ColoredChunk, triggers mesh to update
    zox_system(
        colored_chunk_mesh_trigger_system,
        zoxp_update,
        [none] chunks3.Chunk3,
        [none] chunks3.ColorChunk,
        [none] chunks3.ChunkUpdate,
        [none] !rendering.BuildMesh,
    );
    // VoxLods, triggers its lod meshes to update
    zox_system(
        vox_lods_mesh_trigger_system,
        zoxp_update,
        [none] chunks3.Chunk3,
        [none] meshing3.VoxLods,
        [none] chunks3.ChunkUpdate,
    );
    // Colored
    zox_system(
        chunk_colors_build_system,
        zoxp_octree_read,
        [in] chunks3.VoxelNode,
        [in] chunks.NodeDepth,
        [in] rendering.RenderDepth,
        [in] chunks3.ChunkNeighbors,
        [in] colorz.ColorRGBs,
        [in] chunks3.ChunkSize,
        [in] blocks.BlockScale,
        [out] rendering.MeshIndicies,
        [out] rendering.MeshVertices,
        [out] rendering.MeshColors,
        [none] chunks3.ColorChunk,
        [none] rendering.BuildMesh,
        [none] !rendering.GpuMesh,
    );
    // gpu vox meshes' counts, once back: drawn, or meshed again bigger (sys/vox_gpu.c)
    zox_system_1(
        vox_gpu_count_system,
        zoxp_gpu_upload,
        [in] rendering.MeshCommandGPULink,
        [out] rendering.MeshFence,
        [out] rendering.MeshRenderCount,
        [out] rendering.MeshFaceRoom,
        [out] rendering.GridFaces,
        [none] rendering.GpuMesh,
        [none] !rendering.UvsGPULink,
    );
    // gpu vox meshes (lods, colored chunks and their see through children) dispatched from their filled grids
    //  (sys/vox_gpu.c)
    zox_system_1(
        vox_gpu_mesh_system,
        zoxp_gpu_upload,
        [in] rendering.MeshGPULink,
        [in] rendering.ColorsGPULink,
        [in] rendering.GridFaces,
        [out] rendering.GridVoxels,
        [out] rendering.MeshFaceRoom,
        [out] rendering.MeshRenderCount,
        [none] rendering.GpuMesh,
        [none] rendering.GridFilled,
        [none] !rendering3.SkeletonMesh,
        [none] !rendering.UvsGPULink,
        [none] !core.PreInitialize,
        [none] !core.Initialize,
    );
    // Builds lod meshes from their parent VoxLods
    zox_system(
        vox_lod_mesh_build_system,
        zoxp_octree_read,
        [in] rendering.RenderDepth,
        [out] rendering.MeshIndicies,
        [out] rendering.MeshVertices,
        [out] rendering.MeshColors,
        [none] meshing3.VoxLodMesh,
        [none] rendering.BuildMesh,
        [none] !rendering.GpuMesh,
    );
    // fills gpu vox meshes' grids (lods, colored chunks and their see through children) from their trees, worker
    //  threads (sys/vox_gpu.c)
    zox_system(
        vox_gpu_grid_system,
        zoxp_octree_read,
        [out] rendering.GridVoxels,
        [out] rendering.GridFaces,
        [out] rendering.MeshVertices,
        [none] rendering.GpuMesh,
        [none] rendering.BuildMesh,
        [none] !rendering3.SkeletonMesh,
        [none] !rendering.UvsGPULink,
        [none] !core.PreInitialize,
        [none] !core.Initialize,
    );
    zox_observer(chunk_neighbors_changed_event, EcsOnSet, [in] chunks3.ChunkNeighbors, [none] chunks3.Chunk3);
    zox_system(
        chunk_sides_trigger_system,
        zoxp_update,
        [none] chunks3.Chunk3,
        [none] chunks3.ChunkUpdate,
        // [none] chunks.ChunkTextured,
    );
    zox_system(
        chunk_neighbors_sides_trigger_system,
        zoxp_update,
        [in] chunks3.ChunkNeighbors,
        [out] ?chunks3.ChunkEditSides,
        [none] chunks3.ChunkUpdate,
        [none] chunks.ChunkTextured
    );
    // Spawn mesh when voxel updates
    zox_system_1(
        chunk_mesh_spawn_system,
        zoxp_spawn,
        [in] transforms.TransformMatrix,
        [in] rendering.RenderDepth,
        [in] chunks3.VoxelNode,
        [out] chunks3.VoxelNodeLock,
        [out] meshing3.ChunkMeshTimer,
        [none] chunks3.ChunkUpdate,
        [none] chunks.ChunkTextured,
    );
    zox_system_1(
        chunk_mesh_spawn2_system,
        zoxp_spawn,
        [in] transforms.TransformMatrix,
        [in] rendering.RenderDepth,
        [in] chunks3.VoxelNode,
        [out] chunks3.VoxelNodeLock,
        [out] chunks3.ChunkLodDirty,
        [out] meshing3.ChunkMeshTimer,
        [none] chunks.ChunkTextured,
    );
    zox_system(
        chunk_textured_build_system,
        zoxp_octree_read,
        [in] rendering.RenderDepth,
        [out] rendering.MeshIndicies,
        [out] rendering.MeshVertices,
        [out] rendering.MeshUVs,
        [out] rendering.MeshColors,
        [none] rendering.ChunkMesh,
        [none] rendering.BuildMesh,
        [none] !core.BuildDisabled,
        [none] !rendering.GpuMesh,
    );
}
