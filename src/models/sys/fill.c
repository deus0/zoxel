// Uses a model node to fill with shape data
// fill nodes: an ellipsoid around a centre, box nodes a box from a corner (voxel 0 is air, it cuts)
typedef struct {
    byte depth;
    byte3 bounds;
    byte value;
    VoxelNode* voxels;
    MaskOctree* mask;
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
    } else {
        voctree_fill_cube(write->voxels, write->depth, write->value, position, size);
    }
}

void process_node_model_fill(ecs* world, entity node, entity vox, lint seed, byte3 bounds, byte3 position, byte3 size) {
    byte fill_type = zox_getv(node, NodeVoxel);
    byte model_depth = zox_getv(vox, NodeDepth);
    const ColorRGBs* colors = zox_get(vox, ColorRGBs);
    if (!colors->length) {
        zox_loge("vox [%s] has no colors", zox_getn(vox));
        return;
    }
    if (fill_type > colors->length) {
        zox_loge("fill type is out of bounds [%i]", fill_type, colors->length);
        fill_type = 0;
    }
    VoxelNode* voctree = zox_getm(vox, VoxelNode);
    spinlock* write_lock = zox_octree_lock(world, vox);
    zox_octree_lock_begin(write_lock);
    const byte node_type = zox_getv(node, NodeType);
    const entity shape = zox_get_link(world, node, Shape3Link);
    if (zox_valid(shape)) {
        ModelShapeWrite write = { model_depth, bounds, fill_type, voctree, NULL };
        if (node_type == zox_model_node_hollow) {
            write.mask = zox_getm(vox, MaskOctree);
        }
        shape3_visit_boxes(world, shape, model_shape_write_box, &write);
        if (node_type == zox_model_node_hollow) {
            const entity cutout = zox_get_link(world, node, Shape3CutoutLink);
            write.mask = NULL;
            write.value = 0;
            shape3_visit_boxes(world, cutout, model_shape_write_box, &write);
        }
    } else {
        model_shape_transform(model_depth, bounds, &position, &size);
        if (node_type == zox_model_node_hollow) {
            MaskOctree* mask = zox_getm(vox, MaskOctree);
            const int3 end = {
                int_min(position.x + size.x, octree_size(model_depth)),
                int_min(position.y + size.y, octree_size(model_depth)),
                int_min(position.z + size.z, octree_size(model_depth)) };
            for (int x = position.x; x < end.x; x++)
            for (int y = position.y; y < end.y; y++)
            for (int z = position.z; z < end.z; z++) {
                set_MaskOctree(mask, model_depth, (byte3) { x, y, z }, 1);
            }
            const byte thickness = zox_getv(node, NodeThickness);
            if (size.x > 2 * thickness && size.y > 2 * thickness && size.z > 2 * thickness) {
                voctree_fill_cube(voctree, model_depth, 0, byte3_add(position, byte3_single(thickness)),
                    (byte3) { size.x - 2 * thickness, size.y - 2 * thickness, size.z - 2 * thickness });
            }
        } else if (node_type == zox_model_node_box || node_type == zox_model_node_fill_shape) {
            voctree_fill_cube(voctree, model_depth, fill_type, position, size);
        } else {
            voctree_fill_ellipsoid(voctree, model_depth, fill_type, position, size);
        }
    }
    zox_octree_lock_end(write_lock);
    // voctree_fill_sphere(voctree, ndepth, vrange.x, byte3_single(vlength / 2), vlength / 2);
    // zox_set(vox, VoxelNodeDirty, { zox_dirty_trigger });
    // zox_log("[%s] New Transform Data at [%i] [%ix%ix%i] s[%ix%ix%i]", zox_get_name(v), ndepth, position.x, position.y, position.z, size.x, size.y, size.z);
    // zox_log("Filling Cube at [%ix%ix%i] s[%ix%ix%i]", position.x, position.y, position.z, size.x, size.y, size.z);
    // zox_log("[%s] OG Transform Data at [%i] [%ix%ix%i] s[%ix%ix%i]", zox_get_name(v), ndepth, position.x, position.y, position.z, size.x, size.y, size.z);
}

// Runs from a Model Node Process
//      This system will simply fill the voxes
void fill_model_node_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = zox_dbg_model_nodes;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ModelSize);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        entity model = zox_get_link(world, e, ModelLink);
        zox_sys_i(ModelSize, bounds);
        if (!zox_valid(model)) {
            zox_logw("[fill_model_node_system] Node has Invalid Model [%s]", zox_getn(e));
            delayed_node_end(world, e);
            continue;
        }
        entity node = zox_get_link(world, e, CurrentNodeLink);
        if (!node) {
            continue;
        }
        if (!zox_valid(node)) {
            zox_logw("Node in Process is Invalid", zox_getn(e));
            return;
        }
        if (!zox_has(node, NodeType)) {
            zox_logw("Node [%s] has no Type.", zox_getn(node));
            continue;
        }
        byte node_type = zox_getv(node, NodeType);
        if (node_type != zox_model_node_fill && node_type != zox_model_node_box && node_type != zox_model_node_hollow &&
            node_type != zox_model_node_fill_shape) {
            continue;
        }
        if (!zox_has(node, NodeVoxel) ||
            !zox_has(node, Shape3Position) ||
            !zox_has(node, Shape3Size))
        {
            zox_loge("[fill_model_node_system] Node [%s] has invalid components for [zox_model_node_fill].",
                zox_getn(node));
            continue;
        }
        byte3 position = zox_getv(node, Shape3Position);
        byte3 size = zox_getv(node, Shape3Size);
        lint seed = zox_has(model, Seed) ?
            zox_getv(model, Seed) : 0;
        // byte depth = zox_getv(node, NodeDepth);
        // for each model LOD, run shapes
        if (dbg_log) {
            zox_log("[Fill] ModelNode [%s] Seed %i",
                zox_getn(model),
                seed);
        }
        entity vox = model;
        if (!zox_has(vox, NodeDepth) ||
            !zox_has(vox, ColorRGBs) ||
            !zox_has(vox, VoxelNode))
        {
            zox_loge("[Fill] Model [%s] has Invalid Components",
                zox_getn(vox));
        } else {
            process_node_model_fill(
                world,
                node,
                vox,
                seed,
                bounds->value,
                position,
                size);
        }
        delayed_node_end(world, e);
    }
    zox_sys_on_end();
} zoxd_system(fill_model_node_system);
