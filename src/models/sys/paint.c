// Uses a model node to fill with shape data
// DialogueUILink

void process_node_model_paint(
    ecs* world,
    entity node,
    entity vox,
    lint seed,
    byte3 position,
    byte3 size)
{
    if (!zox_valid(node) || !zox_valid(vox)) {
        return;
    }
    if (!zox_has(node, NodeVoxel)) {
        zox_loge("[process_node_model_paint] Node [%s] has invalid components.", zox_getn(node));
        return;
    }
    if (!zox_has(vox, NodeDepth) || !zox_has(vox, ColorRGBs) || !zox_has(vox, VoxelNode)) {
        zox_loge("[process_node_model_paint] Vox [%s] has invalid components.", zox_get_name(vox));
        return;
    }
    byte paint_type = zox_getv(node, NodeVoxel);
    byte model_depth = zox_getv(vox, NodeDepth);
    const ColorRGBs* colors = zox_get(vox, ColorRGBs);
    VoxelNode* voctree = zox_getm(vox, VoxelNode);
    if (!paint_type) {
        zox_loge("Cannot paint air type.");
        return;
    }
    // NOTE: Scales node sizing to the Vox Size
    shift_node_transform(model_depth, &position, &size);
    byte color_index = paint_type - 1;
    if (color_index >= colors->length) {
        zox_loge("Paint Index OOB [%i] colors [%i]", paint_type, colors->length);
        return;
    }
    // the vox's octree locked while written, readers can run alongside (thread_safety.md)
    spinlock* write_lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(write_lock);
    voctree_paint(voctree, model_depth, paint_type, position, size);
    zox_octree_lock_end(write_lock);
    // zox_log("     - Painting at [%ix%ix%i] s[%ix%ix%i] :: v%i %ix%ix%i", position.x, position.y, position.z, size.x, size.y, size.z, paint_type, vcolor.r, vcolor.g, vcolor.b);
}

// a paint node: its "shape" input's box painted (sys/paint.c), a sprinkle or speckle node's dots or a stripes node's lines in it
void model_paint_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    const entity node = s->step->node;
    byte3 position, size;
    if (!zox_has(node, NodeVoxel) || !model_node_box(world, run, s, &position, &size)) {
        zox_loge("[paint] node [%s] has no voxel or shape input", zox_getn(node));
        return;
    }
    if (!zox_has(vox, NodeDepth) || !zox_has(vox, ColorRGBs) || !zox_has(vox, VoxelNode)) {
        zox_loge("[paint] model [%s] has invalid components", zox_getn(vox));
        return;
    }
    const lint seed = zox_has(vox, Seed) ? zox_getv(vox, Seed) : 0;
    if (zox_has(node, ModelPaintNode)) {
        process_node_model_paint(world, node, vox, seed, position, size);
    } else if (zox_has(node, ModelStripesNode)) {
        process_node_model_stripes(world, node, vox, position, size);
    } else {
        process_node_model_sprinkle(world, node, vox, seed, position, size);
    }
}
