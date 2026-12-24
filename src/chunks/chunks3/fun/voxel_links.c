// A chunk's voxel links: the entity a voxel holds (a block vox, a block's health), found by its position
//  - the one way tests find them (vode_links_unload, vode_links_stream, perf_vode_edits)
//  - links live in the chunk's octree (a linked node, OctreeLink)

// the entity linked at a voxel (the chunk's NodeDepth), 0 if none
entity chunk_voxel_link(ecs* world, entity chunk, byte3 position) {
    if (!zox_valid(chunk) || !zox_has(chunk, VoxelNode)) {
        return 0;
    }
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_read_begin(lock);
    const VoxelNode* node = get_VoxelNode(zox_get(chunk, VoxelNode), zox_getv(chunk, NodeDepth), position);
    const entity e = node && is_linked_VoxelNode(node) ? get_entity_VoxelNode(node) : 0;
    zox_octree_read_end(lock);
    return e;
}

static inline uint voxel_links_count_node(ecs* world, const VoxelNode* node, uint* valid) {
    if (is_linked_VoxelNode(node)) {
        *valid += zox_valid(get_entity_VoxelNode(node));
        return 1;
    }
    const VoxelNode* kids = get_children_VoxelNode(node);
    uint count = 0;
    for (byte i = 0; kids && i < octree_length; i++) {
        count += voxel_links_count_node(world, &kids[i], valid);
    }
    return count;
}

// how many links a chunk holds, valid: how many of them are to valid entities
uint chunk_voxel_links_count(ecs* world, entity chunk, uint* valid) {
    *valid = 0;
    if (!zox_valid(chunk) || !zox_has(chunk, VoxelNode)) {
        return 0;
    }
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_read_begin(lock);
    const uint count = voxel_links_count_node(world, zox_get(chunk, VoxelNode), valid);
    zox_octree_read_end(lock);
    return count;
}

// the bytes a chunk's links take: an OctreeLink allocated for each
uint chunk_voxel_links_bytes(ecs* world, entity chunk) {
    uint valid;
    return chunk_voxel_links_count(world, chunk, &valid) * sizeof(OctreeLink);
}
