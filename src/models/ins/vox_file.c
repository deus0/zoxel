void set_as_debug_vox(ecs *world, entity e) {
    ColorRGBs* colorRGBs = zox_getm(e, ColorRGBs);
    resize_memory_component(ColorRGBs, colorRGBs, color_rgb, 1);
    colorRGBs->value[0] = (color_rgb) { 223, 239, 2 };
    zox_set(e, ChunkSize, { { 1, 1, 1 } });
    VoxelNode* voxelNode = zox_getm(e, VoxelNode);
    fill_octree(voxelNode, 1, 1);
}

byte is_vox_valid(const vox_file *vox) {
    return (vox && vox->chunks);
}

byte pick_node_depth(int3 size) {
    int max_dim = int_max(size.x, int_max(size.y, size.z));
    byte depth = 0;
    while ((1 << depth) < max_dim) {
        depth++;
    }
    return depth;
}

// TODO: we should pick the depth that matches the size of the model
//      - then we scale the model to fit our world
void set_vox_file(
    ecs *world,
    entity e,
    const vox_file* vox,
    byte reducer,
    float bscale)
{
    if (!is_vox_valid(vox)) {
        zox_loge("error reading voxfile");
        set_as_debug_vox(world, e);
        return;
    }
    byte reduction_length = powers_of_two[reducer];
    const byte* voxels = vox->chunks[0].xyzi.voxels;
    const int3 file_size = vox->chunks[0].size.xyz;
    int3 size = file_size;
    byte node_depth = pick_node_depth(size);
    if (node_depth - reducer <= 0) {
        return;
    }
    node_depth -= reducer;
    int length = powers_of_two[node_depth];
    // int max_dim = int_max(size.x, int_max(size.y, size.z));
    int3 rsize = size;  // the size it is shrunk to
    rsize.x /= reduction_length;
    rsize.y /= reduction_length;
    rsize.z /= reduction_length;
    size = int3_single(length);
    // REMEMBER: Offset is broken atm, i think build mesh still checks the bounds
    //      And we are just offsetting from the corner anyway
    /*zox_log("Setting VoxFile:");
    zox_log("   - reducer [%i]", reducer);
    zox_log("   - node_depth [%i]", node_depth);
    zox_log("   - length [%i]", length);
    zox_log("   - scale [%f]", scale);
    zox_log("   - size(og) [%ix%ix%i]", ogsize.x, ogsize.y, ogsize.z);
    zox_log("   - size(reduced) [%ix%ix%i]", rsize.x, rsize.y, rsize.z);
    zox_log("   - offset [%ix%ix%i]", offset.x, offset.y, offset.z);*/
    zox_setv(e, BlockScale, bscale);
    zox_setv(e, NodeDepth, node_depth);
    zox_setv(e, ChunkSize, rsize);
    VoxelNode* node = zox_getm(e, VoxelNode);
    // wheres our offset for our vox model into a new grid??
    int3 position;
    int vox_index;
    for (position.x = 0; position.x < size.x; position.x++) {
        for (position.y = 0; position.y < size.y; position.y++) {
            for (position.z = 0; position.z < size.z; position.z++) {
                // at least bound it there
                if (position.x >= file_size.x || position.y >= file_size.y || position.z >= file_size.z) {
                    continue;
                }
                // we need to adjust our position GET too
                int3 gpos = position;
                gpos.x *= reduction_length;
                gpos.y *= reduction_length;
                gpos.z *= reduction_length;
                if (gpos.x >= file_size.x || gpos.y >= file_size.y || gpos.z >= file_size.z) {
                    continue;
                }
                vox_index = int3_array_index(gpos, file_size);

                if (!voxels[vox_index]) {
                    continue;
                }
                set_VoxelNode(node, node_depth, int3_to_byte3(position), voxels[vox_index]);
            }
        }
    }
    zox_add(e, VoxelNodeDirty);
    // Copy our file into our colors
    int clength = vox->palette.values_length;
    ColorRGBs* colors = zox_getm(e, ColorRGBs);
    resize_ColorRGBs(colors, clength);
    memcpy(colors->value, vox->palette.values_rgb, clength * sizeof(color_rgb));
}
