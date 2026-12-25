#include "settings.c"
#include "bounds.c"
#include "generate.c"
#include "bone_render.c"
#include "head_bob.c"
#include "head_look.c"
#include "swing_mark.c"
#include "init.c"
#include "arm_swing.c"
#include "arm_control.c"
#include "balance.c"
#include "arm_raise.c"
#include "skeleton_meshes.c"
#include "skeleton_gpu.c"
#include "simulation.c"
#include "bodies.c"
zoxc_system_dirty(Skeleton);

void zox_systems_bones(ecs *world) {
    zoxd_system_dirty(Skeleton);
    // NOTE: timing specific, fucks up if changes position: before every zoxp_update system that reads Bounds3D
    zox_system(
        bounds3_grow_system,
        zoxp_update,
        [in] chunks3.ChunkSize,
        [in] blocks.BlockScale,
        [out] transforms3.Bounds3D,
        [none] chunks3.VoxelNodePostDirty,
    );
    zox_system(
        vox_link_bounds3_grow_system,
        zoxp_update,
        [out] transforms3.Bounds3D,
        [none] chunks3.VoxOwner,
    );
    // Spawns, reuses and swaps a skeleton mesh per render depth
    zox_system_1(
        skeleton_meshes_system,
        zoxp_spawn,
        [none] bones.Skeleton,
    );
    // Builds skeleton meshes from their parents vox
    zox_system(
        skeleton_mesh_build_system,
        zoxp_octree_read,
        [in] rendering.RenderDepth,
        [out] rendering.MeshIndicies,
        [out] rendering.MeshVertices,
        [out] rendering.MeshColors,
        [none] rendering3.SkeletonMesh,
        [none] rendering.BuildMesh,
        [none] !rendering.GpuMesh,
    );
    // fills gpu skeleton meshes' grids from their vox, read as the cpu build reads it (sys/skeleton_gpu.c)
    zox_system(
        skeleton_mesh_grid_system,
        zoxp_octree_read,
        [in] rendering.RenderDepth,
        [out] rendering.GridVoxels,
        [out] rendering.GridFaces,
        [out] rendering.MeshVertices,
        [none] rendering3.SkeletonMesh,
        [none] rendering.GpuMesh,
        [none] rendering.BuildMesh,
        [none] !core.PreInitialize,
        [none] !core.Initialize,
    );
    // meshes and weights gpu skeleton meshes on the gpu from their filled grids (sys/skeleton_gpu.c)
    zox_system_1(
        skeleton_mesh_gpu_system,
        zoxp_gpu_upload,
        [in] rendering.RenderDepth,
        [in] rendering.MeshGPULink,
        [in] rendering.ColorsGPULink,
        [in] rendering3.BoneIndexGPULink,
        [in] rendering.GridFaces,
        [out] rendering.GridVoxels,
        [out] rendering.MeshFaceRoom,
        [out] rendering.MeshRenderCount,
        [none] rendering3.SkeletonMesh,
        [none] rendering.GpuMesh,
        [none] rendering.GridFilled,
        [none] !core.PreInitialize,
        [none] !core.Initialize,
    );
    // a swing passing its marks sets SwingMark (main thread: observers react, spawning sounds and particles); in the
    //  spawn phase with the other main thread ones (in update its sync point split the threaded ones, tst bone_rebuild)
    zox_system_1(
        swing_mark_system,
        zoxp_spawn,
        [in] SwingStart,
        [in] SwingSpeed,
        [in] SwingKind,
        [in] SwingMark,
        [none] Skeleton
    );
    zox_system(
        head_animate_system,
        zoxp_update,
        [none] bones.Skeleton,
        [none] bones.SkeletonUpdate,
    );
    zox_system(
        bone_index_generate_system,
        zoxp_update,
        [none] bones.Skeleton,
        [none] bones.SkeletonUpdate,
    );
    zox_system(
        bone_index_generate_system2,
        zoxp_update,
        [out] rendering.MeshVertices,
        [out] rendering3.BoneIndexes,
        [out] rendering.MeshIndicies,
        [out] rendering.MeshColors,
        [none] rendering3.SkeletonMesh,
        [none] rendering.BuildMeshWeights,
        [none] !rendering.GpuMesh,
    );
    // a near body tipped by a shove, catching itself, falling and getting up: before the walk poses it
    zox_system(
        balance_system,
        zoxp_update,
        [in] rendering3.BoneLinks,
        [in] bones.WalkState,
        [in] bones.AirBlend,
        [out] bones.LandDip,
        [out] bones.Balance,
        [none] bones.Skeleton,
        [none] physics.SimulationNear
    );
    zox_system(
        arm_control_system,
        zoxp_update,
        [in] bones.WalkState,
        [out] bones.SwingPhase,
        [out] bones.SwingBlend,
        [in] bones.CrouchState,
        [out] bones.CrouchBlend,
        [out] bones.RunBlend,
        [out] bones.AirBlend,
        [out] bones.LandDip,
        [out] bones.JumpCrouch,
        [out] bones.WalkBob,
        [out] bones.MotionVelocity,
        [out] bones.MotionLean,
        [in] bones.FeetDrop,
        [none] bones.Skeleton
    );
    // after the run it takes off the head (RunBlend): before it, a frame behind the chest
    zox_system(
        head_look_system,
        zoxp_update,
        [in] transforms3.Position3D,
        [out] transforms3.LocalRotation3D,
        [none] HeadBone,
        [none] !HeadHeld
    );
    zox_system(
        shoulder_raise_system,
        zoxp_update,
        [in] bones.RaiseShoulder,
        [none] bones.Skeleton
    );
    zox_system_1(
        bone_gizmo_system,
        zoxp_spawn,
        [in] transforms3.Position3D,
        [in] bones.BoneSize,
        [none] bones.Bone
    );
    zox_system(
        body_simulation_chunk_system,
        zoxp_update,
        [in] rendering.RenderDistance,
        [in] chunks3.ChunkEntities,
        [none] chunks3.Chunk3,
        [none] bones.SimulateChunkBodies
    );
    zox_observer(chunk_bodies_distance_event, EcsOnSet, [in] rendering.RenderDistance);
    // a near skeleton's bones as bodies on their joints (SimulationNear: fun/bodies.c), after every pose writer
    zox_system(
        bone_bodies_system,
        zoxp_bodies,
        [in] rendering3.BoneLinks,
        [out] physics.Mass,
        [none] bones.Skeleton,
        [none] physics.SimulationNear
    );
}
