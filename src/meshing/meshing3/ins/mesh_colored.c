// a chunk3 parent's colored chunk (spawn_chunk3_parent_colored_chunk) drawn as its own mesh: by vox_render_system, its
//  see through child by vox_transparent_render_system
void mesh_colored_chunk(ecs* world, entity e) {
    zox_add(e, VoxMesh);
    if (zox_vox_gpu_meshing && zox_gpu_compute_supported()) {
        zox_add(e, GpuMesh);    // meshed on the gpu (sys/vox_gpu.c vox_gpu_grid_system)
        zox_setv(e, MeshFaceRoom, 0);
        zox_setv(e, MeshCommandGPULink, guint2_zero);
        zox_setv(e, MeshFence, 0);
        zox_add(e, GridVoxels);
        zox_setv(e, GridFaces, 0);
    }
}
