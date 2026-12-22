// what meshing adds to the chunk prefabs of chunks3, before any prefab above builds on them

// a chunk that is its own mesh
void prefab_add_chunk_mesh(ecs* world, entity e) {
    zox_add(e, Mesh);
    zox_setv(e, MeshIndicies, 0);
    zox_setv(e, MeshRenderCount, 0);
    zox_setv(e, MeshVertices, 0);
    zox_setv(e, MeshGPULink, 0);
    zox_setv(e, Brightness, 1);
}

void prefab_add_static_chunk_mesh(ecs* world, entity e) {
    zox_setv(e, Brightness, 1);
    zox_setv(e, MeshIndicies, 0);
    zox_setv(e, MeshVertices, 0);
}

// a chunk meshed by its materials' children (fun/materials.c): nothing shown yet
void prefab_add_chunk_materials(ecs* world, entity e) {
    zox_add(e, ChunkMeshTimer);
    zox_setv(e, ActiveDepth, chunk_side_open);
    zox_setv(e, ChunkTransitionQueued, 0);
}

void prefab_add_chunk3_parent_meshing(ecs* world, entity e) {
    zox_setv(e, ChunkTransitionQueue, 0);
    // gpu meshing's (lights3/sys/gpu_mesh.c), made on its first gpu mesh: here so that's a set, not an add (an add at
    //  its first mesh was lost, its program and grids made twice, one leaked)
    zox_setv(e, ComputeGPULink, 0);
    zox_setv(e, GridGPULink, guint2_zero);
}
