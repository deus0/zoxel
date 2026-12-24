// Runs stripes nodes (voctree_stripes): Count stripes of its NodeVoxel, each a blueprint voxel wide at any depth
void process_node_model_stripes(ecs* world, entity node, entity vox, byte3 position, byte3 size) {
    const byte value = zox_getv(node, NodeVoxel);
    const byte model_depth = zox_getv(vox, NodeDepth);
    const ColorRGBs* colors = zox_get(vox, ColorRGBs);
    if (!value || value > colors->length) {
        zox_loge("[stripes] node [%s] voxel [%i] isn't one of [%i] colors", zox_getn(node), value, colors->length);
        return;
    }
    shift_node_transform(model_depth, &position, &size);
    const byte width = model_depth > nodegraph_max_depth ? 1 << (model_depth - nodegraph_max_depth) : 1;
    VoxelNode* voctree = zox_getm(vox, VoxelNode);
    spinlock* write_lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(write_lock);
    voctree_stripes(voctree, model_depth, value, position, size, zox_has(node, Count) ? zox_getv(node, Count) : 1, width);
    zox_octree_lock_end(write_lock);
}
