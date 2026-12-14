// Runs sprinkle and speckle nodes from a model process (voctree_sprinkle)
//  - the box scales like paint and fill (to the model's size, then its depth)
//  - a dot is a voxel at the node's NodeDepth (i.e. 4: it stays at Block Res 4's lod), else at the model's
//  - Count is the most dots, each model rolls 2/3 to all of it (variation); at the blueprint's depth, a finer model gets more (as its surface has more voxels), so it looks alike
//  - seeded by the model's seed and the node's place in its graph, so variants differ and redoing one doesn't
void process_node_model_sprinkle(ecs* world, entity node, entity vox, lint seed, byte3 position, byte3 size) {
    const byte value = zox_getv(node, NodeVoxel);
    const byte model_depth = zox_getv(vox, NodeDepth);
    const ColorRGBs* colors = zox_get(vox, ColorRGBs);
    if (!value || value > colors->length) {
        zox_loge("[sprinkle] node [%s] voxel [%i] isn't one of [%i] colors", zox_getn(node), value, colors->length);
        return;
    }
    shift_node_transform(model_depth, &position, &size);
    int count = zox_has(node, Count) ? zox_getv(node, Count) : 1;
    const int shift = (int) model_depth - (int) nodegraph_max_depth;
    if (shift > 0) {
        count <<= 2 * shift;
    } else if (shift < 0) {
        count >>= -2 * shift;
        if (count < 1) {
            count = 1;
        }
    }
    const byte raised = zox_has(node, ModelSprinkleNode);
    const uint node_seed = (uint) seed * 2654435761u + (uint) position.x * 73856093u +
        (uint) position.y * 19349663u + (uint) position.z * 83492791u + value;
    // Count is the most: each model rolls two thirds to all of it, so variants differ in how many too
    const int fewest = (2 * count + 2) / 3;
    count = fewest + (int) (seed_rand(node_seed + 101) % (uint) (count - fewest + 1));
    VoxelNode* voctree = zox_getm(vox, VoxelNode);
    spinlock* write_lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(write_lock);
    // a dot is one voxel at the node's depth (NodeDepth), else one of the model's
    const byte dot_depth = zox_has(node, NodeDepth) && zox_getv(node, NodeDepth) ? zox_getv(node, NodeDepth) : model_depth;
    const int dot = dot_depth < model_depth ? 1 << (model_depth - dot_depth) : 1;
    voctree_sprinkle(voctree, model_depth, value, position, size, count, node_seed, raised, dot);
    zox_octree_lock_end(write_lock);
}

