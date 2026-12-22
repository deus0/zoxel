// The fixture cave_worms and cave_mouths share: a region of the explicit world's terrain and the four beside it, planned by
//  the real system, and one more the same as the first; their ground stone, a chunk carved as it's asked for
#define zox_tst_cave_regions_count 6
static entity zox_tst_cave_regions[zox_tst_cave_regions_count];

static byte zox_tst_cave_regions_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    entity* regions = zox_tst_cave_regions;
    if (!regions[0]) {
        const int length = octree_size(zox_getv(terrain, NodeDepth)) * region_dividor;
        const int2 positions[zox_tst_cave_regions_count] = { { 3, -2 }, { 2, -2 }, { 4, -2 }, { 3, -3 }, { 3, -1 }, { 3, -2 } };
        for (byte i = 0; i < zox_tst_cave_regions_count; i++) {
            const int2 p = positions[i];
            regions[i] = spawn_region(world, prefab_region, terrain, position_seed2(zox_getv(terrain, Seed), p), p, int2_one,
                int2_scale1(p, length), int2_single(length));
            zox_tst_generate_from(world, regions[i], NULL, 0);
        }
        zox_tst_waiting = "the regions' worms";
        return 0;
    }
    for (byte i = 0; i < zox_tst_cave_regions_count; i++) {
        if (zox_has(regions[i], Generating)) {
            return 0;
        }
    }
    return 1;
}

// a block open: the chunk it's in carved by its own region alone, the first count of the regions there; the last chunk kept
static byte zox_tst_cave_open(ecs* world, int3 block, byte count) {
    static VoxelNode voxels;
    static int3 last;
    static byte last_count;
    const int3 chunk = { floor_div(block.x, 16), floor_div(block.y, 16), floor_div(block.z, 16) };
    const int3 low = int3_scale(chunk, 16);
    if (count != last_count || !int3_equals(chunk, last)) {
        if (last_count) {
            close_VoxelNode(&voxels);
        }
        last = chunk;
        last_count = count;
        octree_create(&voxels, sizeof(VoxelNode), 1);
        CaveSegments segments = { 0 };
        for (byte i = 0; i < count; i++) {
            const int2 at = zox_getv(zox_tst_cave_regions[i], BlockPosition2), size = zox_getv(zox_tst_cave_regions[i], BlockSize2);
            if (low.x >= at.x && low.z >= at.y && low.x < at.x + size.x && low.z < at.y + size.y) {
                cave_segments_in(world, zox_tst_cave_regions[i], low, int3_add(low, int3_single(15)), &segments);
            }
        }
        cave_carve(&voxels, 4, low, 1, chunk.y == -render_distance_y, &segments);
        dispose_CaveSegments(&segments);
    }
    return !getv_VoxelNode(&voxels, 4, int3_to_byte3(int3_sub(block, low)));
}

static inline int3 zox_tst_cave_block(float3 p) {
    return (int3) { (int) floorf(p.x), (int) floorf(p.y), (int) floorf(p.z) };
}

static inline uint zox_tst_cave_region_worms(ecs* world, entity region, entity* worms) {
    return zox_get_children_by_id(world, region, worms, zox_children_capacity, zox_id(CaveWorm));
}
