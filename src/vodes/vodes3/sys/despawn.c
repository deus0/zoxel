// streamed out (doc/design/blocks.md): a block vox lets go of its voxel at once (a vode no more) and fades out as its
//  chunk's child, deleted once hidden, as a broken block's cracks pop out (block_crack_break); loaded again first, it
//  turns back (vode_fade_back), its chunk deleted (a teleport) takes it at once
//  - the rest (world blocks, no fade) are deleted
static inline void vode_fade_out(ecs* world, VoxelNode* node) {
    const entity e = get_entity_VoxelNode(node);
    if (!zox_valid(e) || !zox_has(e, MeshFade)) {
        if (!destroy_node_link_VoxelNode(world, node)) {
            zox_loge("failed to destroy voxel instance")
        }
        return;
    }
    dispose_node_link_VoxelNode(node);
    // still fading in: out from there
    const float hidden = zox_has(e, MeshFading) ? zox_getv(e, MeshFade) : 0;
    mesh_fade_out(world, e);
    zox_setv(e, MeshFade, hidden);
    zox_setv(e, DestroyInTime, mesh_fade_time);
}

void destroy_vodes(ecs *world, VoxelNode *node) {
    if (is_closed_VoxelNode(node)) {
        return;
    } else if (is_linked_VoxelNode(node)) {
        vode_fade_out(world, node);
    } else if (has_children_VoxelNode(node)) {
        VoxelNode* kids = get_children_VoxelNode(node);
        for (int i = 0; i < octree_length; i++) {
            destroy_vodes(world, &kids[i]);
        }
    }
}

// NOTE: Destroys World Blocks when they are out of range
void vodes_despawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world()
    zox_sys_begin()
    zox_sys_in(RenderDistanceDirty)
    zox_sys_in(RenderDepth)
    zox_sys_out(VoxelNode)
    // zox_sys_out(BlocksSpawned)
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(RenderDistanceDirty, distance_dirty);
        zox_sys_i(RenderDepth, depth);
        zox_sys_o(VoxelNode, node);
        // zox_sys_o(BlocksSpawned, spawned);
        /*if (!spawned->value) {
            continue;
        }*/
        /*if (voxels_dirty->value) {
            continue;
        }*/
        if (distance_dirty->value != zox_dirty_active) {
            continue;
        }
        // only destroy if outside range
        entity terrain = zox_get_parent(world, e);
        byte terrain_depth = zox_getv(terrain, NodeDepth);
        byte in_spawn_zone = depth->value == terrain_depth; // depth->value <= block_vox_render_at_lod
        if (in_spawn_zone) {
            continue;
        }
        // its octree locked while written, readers can run alongside (thread_safety.md)
        spinlock* write_lock = zox_octree_lock(world, e);
        zox_octree_lock_begin(write_lock);
        destroy_vodes(world, node);
        zox_octree_lock_end(write_lock);
        zox_remove(e, BlocksSpawned);
        // spawned->value = 0;
    }
    zox_sys_on_end();
} zoxd_system(vodes_despawn_system);
