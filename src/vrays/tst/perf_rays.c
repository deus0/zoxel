// tst: perf_voxel_rays, rays through voxel chunks (raycast_voxel_node), as a player's aim and an npc's sight cast them
//  - 4 x 4 chunks of 16 blocks, a floor (its top at y 2), nothing over it
//  - reach: from a character's eyes down at the floor before it, 2.3m; along: level through 28m of air, over 4 chunks,
//      hitting nothing; sky: up 4m to the chunk's top, hitting nothing; characters: reach's rays with 64 bodies in
//      every chunk, none in their way, each tested as the box round it
//  - none leaves the loaded chunks: past them a ray hits the last chunk's blocks again (doc/todo/bugs.md)
//  - checks every reach ray hits the floor, the others nothing
//  - run: bash bsh/tst.sh perf_voxel_rays --release
#define zox_tst_vr_rays 1024
#define zox_tst_vr_runs 20
#define zox_tst_vr_side 4
#define zox_tst_vr_depth 4
#define zox_tst_vr_scale 0.5f
#define zox_tst_vr_characters 64

static byte zox_tst_vr_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_vr_cast(ecs* world, const BlockLinks* blocks, const ChunkLinks* links, const char* what, float3 from, float3 way,
    float length, byte expected)
{
    zox_tst_bench bench = { 0 };
    int wrong = 0;
    for (int run = 0; run < zox_tst_vr_runs; run++) {
        const double begin = get_time_ms();
        for (int i = 0; i < zox_tst_vr_rays; i++) {
            const float3 origin = { from.x + (i & 31) * 0.05f, from.y, from.z + (i >> 5) * 0.05f };
            const float3 normal = float3_normalize((float3) { way.x + (i % 7) * 0.003f, way.y, way.z + (i % 5) * 0.003f });
            RaycastVoxelData data = { 0 };
            CharacterRaycast character = { 0 };
            wrong += raycast_voxel_node(world, 0, blocks, links, int3_zero, float3_zero, zox_tst_vr_depth,
                int3_single(octree_size(zox_tst_vr_depth)), 0, origin, normal, int3_zero, zox_tst_vr_scale, length, &data,
                &character) != expected;
        }
        zox_tst_bench_add(&bench, get_time_ms() - begin, zox_tst_vr_rays);
    }
    zox_tst_check(!wrong, "[%s] [%i] of [%i] rays didn't end as they should ([%i])", what, wrong, zox_tst_vr_rays * zox_tst_vr_runs, expected);
    zox_tst_bench_log(&bench, what, "ray");
}

static void zox_tst_perf_voxel_rays_check(ecs* world) {
    const entity block = zox_new();
    zox_setv(block, BlockCollider, zox_block_solid);
    const entity realm = zox_new();
    zox_add(realm, BlockLinks);
    BlockLinks* blocks = zox_getm(realm, BlockLinks);
    add_to_BlockLinks(blocks, block);
    ChunkLinks links = { .value = create_int3_hashmap(64) };
    const int length = octree_size(zox_tst_vr_depth);
    entity chunks[zox_tst_vr_side * zox_tst_vr_side];
    for (int c = 0; c < zox_tst_vr_side * zox_tst_vr_side; c++) {
        const entity chunk = zox_new();
        zox_setv(chunk, NodeDepth, zox_tst_vr_depth);
        zox_setv(chunk, RenderDepth, zox_tst_vr_depth);
        zox_add(chunk, ChunkEntities);
        zox_add(chunk, VoxelNode);
        VoxelNode* voxels = zox_getm(chunk, VoxelNode);
        create_VoxelNode(voxels);
        for (int x = 0; x < length; x++) for (int y = 0; y < 4; y++) for (int z = 0; z < length; z++) {
            set_VoxelNode(voxels, zox_tst_vr_depth, (byte3) { x, y, z }, 1);
        }
        reduce_VoxelNode(voxels);
        int3_hashmap_add(links.value, (int3) { c % zox_tst_vr_side, 0, c / zox_tst_vr_side }, chunk);
        chunks[c] = chunk;
    }
    const float3 down = { 1, -1, 0.1f };
    zox_tst_vr_cast(world, blocks, &links, "reach", (float3) { 1, 3.6f, 1 }, down, 4, rayhit_terrain);
    zox_tst_vr_cast(world, blocks, &links, "along", (float3) { 1, 3.6f, 1 }, (float3) { 1, 0, 0.3f }, 28, rayhit_none);
    zox_tst_vr_cast(world, blocks, &links, "sky", (float3) { 1, 3.6f, 1 }, (float3) { 0.1f, 1, 0.1f }, 4, rayhit_none);
    for (int c = 0; c < zox_tst_vr_side * zox_tst_vr_side; c++) {
        for (int i = 0; i < zox_tst_vr_characters; i++) {
            const entity e = zox_new();
            zox_setv(e, Position3D, ((float3) { c % zox_tst_vr_side * 8 + i % 8, 7, c / zox_tst_vr_side * 8 + i / 8 }));
            zox_setv(e, Rotation3D, quaternion_from_axis_angle((float3) { 0, 1, 0 }, i * 0.1f));
            zox_setv(e, Bounds3D, ((float3) { 0.2f, 0.5f, 0.2f }));
            add_to_ChunkEntities(zox_getm(chunks[c], ChunkEntities), e);
        }
    }
    zox_tst_vr_cast(world, blocks, &links, "characters", (float3) { 1, 3.6f, 1 }, down, 4, rayhit_terrain);
    zox_tst_perf("ray_bytes", sizeof(RaycastVoxelData), "bytes a caster keeps");
    dispose_ChunkLinks(&links);
}
