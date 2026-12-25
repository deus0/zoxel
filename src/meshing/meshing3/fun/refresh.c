// every mesh of a kind (ChunkMesh the land's, VoxLodMesh models') built again from its voxels as they are: a setting it's
//  built by changed
void voxel_meshes_refresh(ecs* world, entity kind) {
    entity_array_d* meshes = zox_each_collect(world, kind);
    for (size_t i = 0; i < meshes->size; i++) {
        zox_add(meshes->data[i], BuildMesh);
    }
    dispose_entity_array_d(meshes);
}
