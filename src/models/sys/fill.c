// Uses a model node to fill with shape data
// fill nodes: an ellipsoid around a centre, box nodes a box from a corner (voxel 0 is air, it cuts)
typedef struct {
    byte depth;
    byte3 bounds;
    byte value;
    byte ellipsoid;     // a fill node: an ellipsoid in each box, else the box
    byte thickness;     // a hollow with no cutout: its inside cut this far in, in the model's voxels
    VoxelNode* voxels;
    MaskOctree* mask;   // a hollow's outer: its MaskOctree, not voxels
} ModelShapeWrite;

static inline void model_shape_transform(byte depth, byte3 bounds, byte3* position, byte3* size) {
    if (!byte3_equals(bounds, byte3_zero)) {
        scale_node_transform(bounds, position, size);
    }
    shift_node_transform(depth, position, size);
}

static void model_shape_write_box(byte3 position, byte3 size, void* data) {
    ModelShapeWrite* write = data;
    model_shape_transform(write->depth, write->bounds, &position, &size);
    if (write->mask) {
        const int3 end = {
            int_min(position.x + size.x, octree_size(write->depth)),
            int_min(position.y + size.y, octree_size(write->depth)),
            int_min(position.z + size.z, octree_size(write->depth)) };
        for (int x = position.x; x < end.x; x++)
        for (int y = position.y; y < end.y; y++)
        for (int z = position.z; z < end.z; z++) {
            set_MaskOctree(write->mask, write->depth, (byte3) { x, y, z }, 1);
        }
        const byte t = write->thickness;
        if (t && size.x > 2 * t && size.y > 2 * t && size.z > 2 * t) {
            voctree_fill_cube(write->voxels, write->depth, 0, byte3_add(position, byte3_single(t)),
                (byte3) { size.x - 2 * t, size.y - 2 * t, size.z - 2 * t });
        }
    } else if (write->ellipsoid) {
        voctree_fill_ellipsoid(write->voxels, write->depth, write->value, position, size);
    } else {
        voctree_fill_cube(write->voxels, write->depth, write->value, position, size);
    }
}

// a fill, box, fill shape or hollow node on its run's model: each box of its "shape" input, scaled to the run's size
void model_fill_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    const entity node = s->step->node;
    if (!zox_has(node, NodeVoxel) || !zox_has(vox, NodeDepth) || !zox_has(vox, ColorRGBs) || !zox_has(vox, VoxelNode)) {
        zox_loge("[fill] node [%s] or model [%s] has invalid components", zox_getn(node), zox_getn(vox));
        return;
    }
    if (!model_input_boxes(run, s, zox_id(PinShape), NULL, NULL)) {
        zox_loge("[fill] node [%s] has no shape input", zox_getn(node));
        return;
    }
    byte fill_type = zox_getv(node, NodeVoxel);
    const byte model_depth = zox_getv(vox, NodeDepth);
    const ColorRGBs* colors = zox_get(vox, ColorRGBs);
    if (!colors->length) {
        zox_loge("vox [%s] has no colors", zox_getn(vox));
        return;
    }
    if (fill_type > colors->length) {
        zox_loge("fill type is out of bounds [%i]", fill_type, colors->length);
        fill_type = 0;
    }
    const byte3 bounds = model_run_size(world, run);
    const byte hollow = zox_has(node, ModelHollowNode);
    ModelShapeWrite write = { model_depth, bounds, fill_type, zox_has(node, ModelFillNode), 0, zox_getm(vox, VoxelNode), NULL };
    const byte cutout = hollow && model_input_boxes(run, s, zox_id(PinCutout), NULL, NULL);
    if (hollow) {
        write.mask = zox_getm(vox, MaskOctree);
        write.thickness = !cutout && zox_has(node, NodeThickness) ? zox_getv(node, NodeThickness) : 0;
    }
    spinlock* write_lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(write_lock);
    model_input_boxes(run, s, zox_id(PinShape), model_shape_write_box, &write);
    if (cutout) {
        write = (ModelShapeWrite) { model_depth, bounds, 0, 0, 0, write.voxels, NULL };
        model_input_boxes(run, s, zox_id(PinCutout), model_shape_write_box, &write);
    }
    zox_octree_lock_end(write_lock);
}
