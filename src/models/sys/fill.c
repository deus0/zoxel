// Uses a model node to fill with shape data
// fill nodes: an ellipsoid around a centre, or the cylinder or cone their linked definition is (voctree_fill_round),
//  box nodes a box from a corner (voxel 0 is air, it cuts)
typedef struct {
    byte depth;
    byte3 bounds;
    byte value;
    byte round;         // a fill's kind round each box's centre (shape3_ellipsoid, cylinder, cone), else shape3_box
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
    } else if (write->round) {
        voctree_fill_round(write->voxels, write->depth, write->value, write->round, position, size);
    } else {
        voctree_fill_cube(write->voxels, write->depth, write->value, position, size);
    }
}

static void model_shape_write_voxel(int3 position, void* data) {
    ModelShapeWrite* write = data;
    const byte3 at = int3_to_byte3(position);
    if (write->mask) {
        set_MaskOctree(write->mask, write->depth, at, 1);
    } else {
        set_VoxelNode(write->voxels, write->depth, at, write->value);
    }
}

typedef struct {
    const ModelRunShape* local;
    entity shape;
} ModelFillInput;

static ModelFillInput model_fill_input(const ModelRun* run, const StackRun* s, entity role) {
    const entity source = stack_input_source(s, role);
    const ModelRunShape* local = model_run_shape(s->world, s->own, source);
    const entity shape = !local && source ? zox_get_link(s->world, source, ValueLink) : 0;
    return (ModelFillInput) { local, shape && ecs_is_alive(s->world, shape) ? shape : 0 };
}

static void model_write_shape(ecs* world, entity node, ModelFillInput input, ModelShapeWrite* write) {
    if (input.local) {
        // a fill on a create shape node's box (a part's lobe sized by its run, parts' builds): its linked kind round it
        const entity kind = write->round ? zox_get_link(world, node, Shape3InputLink) : 0;
        if (kind && zox_has(kind, Shape3Volume) && zox_get(kind, Shape3Volume)->kind <= shape3_cone) {
            write->round = zox_get(kind, Shape3Volume)->kind;
        }
        model_shape_write_box(input.local->position, input.local->size, write);
        return;
    }
    const entity shape = input.shape;
    if (!shape) {
        return;
    }
    // Primitive nodes carry their own fitted centre/corner and extent.
    // The linked definition selects the primitive and is shared by all fits: a box from its corner, an ellipsoid,
    // cylinder or cone round its centre.
    const entity definition = shape == node ? zox_get_link(world, node, Shape3InputLink) : 0;
    if (definition && zox_has(definition, Shape3Volume)) {
        const Shape3Volume* volume = zox_get(definition, Shape3Volume);
        if (volume->kind <= shape3_cone) {
            write->round = volume->kind;
            model_shape_write_box(zox_getv(node, Shape3Position), zox_getv(node, Shape3Size), write);
            return;
        }
    }
    if (!shape3_uses_occupancy(world, shape)) {
        shape3_visit_boxes(world, shape, model_shape_write_box, write);
        return;
    }
    const int length = octree_size(write->depth);
    const float base = octree_size(nodegraph_max_depth);
    const float3 bounds = byte3_equals(write->bounds, byte3_zero) ? float3_single(base) : byte3_to_float3(write->bounds);
    const Shape3Transform transform = { float3_scale(bounds, length / (base * base)), float3_zero };
    shape3_visit_occupied(world, shape, transform, int3_single(length), model_shape_write_voxel, write);
}

// a fill, box, fill shape or hollow node on its run's model: each box of its "shape" input, scaled to the run's size
void model_fill_step(ecs* world, ModelRun* run, const StackRun* s, entity vox) {
    const entity node = s->step->node;
    if (!zox_has(node, NodeVoxel) || !zox_has(vox, NodeDepth) || !zox_has(vox, ColorRGBs) || !zox_has(vox, VoxelNode)) {
        zox_loge("[fill] node [%s] or model [%s] has invalid components", zox_getn(node), zox_getn(vox));
        return;
    }
    const ModelFillInput input = model_fill_input(run, s, zox_id(PinShape));
    if (!input.local && !input.shape) {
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
    const byte3 bounds = model_run_size(world, run, vox);
    const byte hollow = zox_has(node, ModelHollowNode);
    ModelShapeWrite write = { model_depth, bounds, fill_type, zox_has(node, ModelFillNode) ? shape3_ellipsoid : shape3_box, 0, zox_getm(vox, VoxelNode), NULL };
    const ModelFillInput cutout = hollow ? model_fill_input(run, s, zox_id(PinCutout)) : (ModelFillInput) { 0 };
    if (hollow) {
        write.mask = zox_getm(vox, MaskOctree);
        write.thickness = !cutout.local && !cutout.shape && zox_has(node, NodeThickness) ? zox_getv(node, NodeThickness) : 0;
    }
    spinlock* write_lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(write_lock);
    model_write_shape(world, node, input, &write);
    if (cutout.local || cutout.shape) {
        write = (ModelShapeWrite) { model_depth, bounds, 0, 0, 0, write.voxels, NULL };
        model_write_shape(world, node, cutout, &write);
    }
    zox_octree_lock_end(write_lock);
}
