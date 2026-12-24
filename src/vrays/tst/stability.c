// tst: raycast_stability, small camera moves near block and chunk boundaries never skip a solid floor
//  - one explicit chunk and block, direct voxel rays, no player or camera animation
//  - run: bash bsh/tst.sh raycast_stability
static byte zox_tst_raycast_stability_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_raycast_stability_check(ecs* world) {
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
    int missed = 0, wrong = 0;
    for (int i = 0; i < 256; i++) {
        const float x = 0.25f + (i & 15) * 0.47f;
        const float z = 0.25f + (i >> 4) * 0.47f;
        const float dx = ((i % 5) - 2) * 0.001f;
        const float dz = ((i % 7) - 3) * 0.001f;
        const float3 normal = float3_normalize((float3) { dx, -1, dz });
        RaycastVoxelData data = { 0 };
        CharacterRaycast characters = { 0 };
        const byte hit = raycast_voxel_node(world, 0, blocks, &links, int3_zero, float3_zero, depth, int3_single(length), 0,
            (float3) { x, 12, z }, normal, int3_zero, scale, 32, &data, &characters);
        missed += hit == rayhit_none;
        wrong += hit != rayhit_none && data.hit_block != block;
    }
    zox_tst_check(!missed, "[%i] of 256 small camera moves missed the solid floor", missed);
    zox_tst_check(!wrong, "[%i] rays hit another block", wrong);
    zox_delete(realm);
    dispose_ChunkLinks(&links);
}

#include "perf_rays.c"
#include "unloaded.c"

void zox_tsts_vrays() {
    zox_tst_add("raycast_stability", zox_tst_raycast_stability_ready, zox_tst_raycast_stability_check, 30);
    zox_tst_set_setup("raycast_stability", NULL, 1);
    zox_tst_add("raycast_unloaded", zox_tst_ray_unloaded_ready, zox_tst_ray_unloaded_check, 30);
    zox_tst_set_setup("raycast_unloaded", NULL, 1);
    zox_tst_add("perf_voxel_rays", zox_tst_vr_ready, zox_tst_perf_voxel_rays_check, 60);
    zox_tst_set_setup("perf_voxel_rays", NULL, 1);
    zox_tst_set_perf("perf_voxel_rays");
}
