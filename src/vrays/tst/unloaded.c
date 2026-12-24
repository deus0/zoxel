// tst: raycast_unloaded, a ray leaving its chunk into an unloaded one hits nothing, not the chunk it left behind
//  - one chunk with a floor layer, no player or camera; a ray up out of the chunk misses, a ray down hits the floor
//  - run: bash bsh/tst.sh raycast_unloaded
static byte zox_tst_ray_unloaded_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_ray_unloaded_check(ecs* world) {
    const byte depth = 4;
    const float scale = 0.5f;
    const entity block = zox_new();
    zox_setv(block, BlockCollider, zox_block_solid);
    const entity realm = zox_new();
    zox_add(realm, BlockLinks);
    BlockLinks* blocks = zox_getm(realm, BlockLinks);
    add_to_BlockLinks(blocks, block);
    zox_set_parent(world, block, realm);
    const entity terrain = zox_new();
    zox_setv(terrain, BlockScale, scale);
    zox_setv(terrain, NodeDepth, depth);
    zox_set_parent(world, terrain, realm);
    ChunkLinks links = { .value = create_int3_hashmap(16) };
    zox_set_ptr(terrain, ChunkLinks, links);
    const entity chunk = zox_new();
    zox_setv(chunk, NodeDepth, depth);
    zox_setv(chunk, RenderDepth, depth);
    zox_add(chunk, ChunkEntities);
    zox_add(chunk, VoxelNode);
    VoxelNode* voxels = zox_getm(chunk, VoxelNode);
    create_VoxelNode(voxels);
    const int length = octree_size(depth);
    for (int x = 0; x < length; x++) for (int z = 0; z < length; z++) {
        set_VoxelNode(voxels, depth, (byte3) { x, 7, z }, 1);
    }
    reduce_VoxelNode(voxels);
    zox_set_parent(world, chunk, terrain);
    int3_hashmap_add(links.value, int3_zero, chunk);
    // a ray up, out of the chunk: the chunk above isn't loaded, its steps are air, nothing is hit
    RaycastVoxelData data = { 0 };
    CharacterRaycast characters = { 0 };
    const byte up = raycast_voxel_node(world, 0, blocks, &links, int3_zero, float3_zero, depth, int3_single(length), 0,
        (float3) { 4, 4.5f, 4 }, float3_normalize((float3) { 0.001f, 1, 0.002f }), int3_zero, scale, 8, &data, &characters);
    zox_tst_check(up == rayhit_none, "a ray up out of the chunk hit [%i], the unloaded chunk above is air", up);
    // a ray down, from the same spot: it hits the floor
    data = (RaycastVoxelData) { 0 };
    characters = (CharacterRaycast) { 0 };
    const byte down = raycast_voxel_node(world, 0, blocks, &links, int3_zero, float3_zero, depth, int3_single(length), 0,
        (float3) { 4, 4.5f, 4 }, float3_normalize((float3) { 0.001f, -1, 0.002f }), int3_zero, scale, 8, &data, &characters);
    zox_tst_check(down == rayhit_terrain, "a ray down hit [%i], it should hit the floor", down);
    zox_tst_check(data.hit_block == block, "a ray down hit a block that isn't the floor");
    zox_delete(realm);
    dispose_ChunkLinks(&links);
}
