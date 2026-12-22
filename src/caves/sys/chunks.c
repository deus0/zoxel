// Carves its region's worms into a chunk as it generates (GenerateCaves, its work as it starts: the observer below),
//  after its landfill, before its vegetation, so towns and dungeons build over them
//  - waits for its region to finish generating: its worms are spawned (deferred) before it does
//  - a loaded chunk never comes here (its observer skips Loaded), so saved edits stay
void cave_chunk_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NodeDepth);
    zox_sys_in(ChunkPosition);
    zox_sys_out(GenerateCounter);
    zox_sys_out(VoxelNode);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(NodeDepth, depth);
        zox_sys_i(ChunkPosition, cposition);
        zox_sys_o(GenerateCounter, counter);
        zox_sys_o(VoxelNode, voctree);
        const entity tunk = zox_get_link(world, e, TunkLink);
        const entity region = zox_valid(tunk) ? zox_get_link(world, tunk, RegionLink) : 0;
        if (zox_valid(region) && zox_has(region, Generating)) {
            continue;
        }
        const entity terrain = zox_get_parent(world, e);
        if (zox_valid(region) && zox_valid(terrain)) {
            const byte terrain_depth = zox_getv(terrain, NodeDepth);
            const int3 low = chunk_position_to_block_position(cposition->value, terrain_depth);
            const int3 high = int3_add(low, int3_single(octree_size(terrain_depth) - 1));
            CaveSegments segments = { 0 };
            cave_segments_in(world, region, low, high, &segments);
            if (segments.length) {
                // its octree locked while written, readers can run alongside (thread_safety.md)
                spinlock* lock = zox_octree_lock(world, e);
                zox_octree_lock_begin(lock);
                cave_carve(voctree, depth->value, low, octree_size(terrain_depth - depth->value),
                    cposition->value.y == -render_distance_y, &segments);
                zox_octree_lock_end(lock);
            }
            dispose_CaveSegments(&segments);
        }
        generate_step_end(world, e, zox_id(GenerateCaves), counter);
    }
    zox_sys_on_end();
} zoxd_system(cave_chunk_system);

// a terrain chunk starts generating (core Generating), not a loaded one: its caves are work to do
void chunk_caves_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateCaves));
}
