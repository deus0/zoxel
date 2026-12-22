void set_vode_lods(ecs *world, const VoxelNode *node, byte render_depth) {
    if (is_closed_VoxelNode(node)) {
        return;
    } else if (is_linked_VoxelNode(node)) {
        entity e = get_entity_VoxelNode(node);
        if (zox_valid(e) && zox_has(e, RenderDepth)) {
            byte current_render_depth = zox_getv(e, RenderDepth);
            // a model bigger than a block keeps its extra depths (block_model_render_depth)
            const byte depth = block_model_render_depth(world, zox_get_link(world, e, ModelLink), render_depth);
            if (current_render_depth != depth) {
                zox_set(e, RenderDepth, { depth });
                if (zox_has(e, Chunk3)) {
                    zox_add(e, UpdateBlockScale);
                }
            }
        }
    } else if (has_children_VoxelNode(node)) {
        VoxelNode* kids = get_children_VoxelNode(node);
        for (byte i = 0; i < octree_length; i++) {
            set_vode_lods(world, &kids[i], render_depth);
        }
    }
}

// NOTE: Sets the World Blocks Depths
void vodes_lod_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(RenderDistance);
    zox_sys_in(VoxelNode);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(RenderDistance, distance);
        zox_sys_i(VoxelNode, node);
        const byte render_depth = camera_distance_to_block_depth(distance->value);
        // its octree locked while walked, writers can run alongside (thread_safety.md)
        spinlock* lock = zox_octree_lock(world, e);
        zox_octree_lock_begin(lock);
        set_vode_lods(world, node, render_depth);
        zox_octree_lock_end(lock);
        zox_remove(e, UpdateVodesLod);
    }
    zox_sys_on_end();
} zoxd_system(vodes_lod_system);

// a chunk with vodes at a new distance: their lods are work to do, and their despawn if it's out of their range (back
//  in range first: not any more)
void vodes_distance_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (!zox_has(e, BlocksSpawned)) {
            continue;
        }
        zox_add(e, UpdateVodesLod);
        const entity terrain = zox_get_parent(world, e);
        if (zox_getv(e, RenderDepth) != zox_getv(terrain, NodeDepth)) {
            zox_add(e, DespawnVodes);
        } else {
            zox_remove(e, DespawnVodes);
        }
    }
}
