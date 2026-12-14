// todo: make this a update function so it does one node at a time! load per entity per depth level to slow it down
/*void clone_vox_data(ecs *world, entity e, entity source, byte max_depth) {
    if (!source) {
        return;
    }
    int3 chunk_size = zox_getv(source, ChunkSize);
    zox_set(e, ChunkSize, { chunk_size });
    const VoxelNode* chunk_octree_source = zox_get(source, VoxelNode);
    const NodeDepth* source_node_depth = zox_get(source, NodeDepth);
    const ColorRGBs* colors_source = zox_get(source, ColorRGBs);
    VoxelNode* dest = zox_getm(e, VoxelNode);
    NodeDepth* nodeDepth = zox_getm(e, NodeDepth);
    ColorRGBs* colors_dest = zox_getm(e, ColorRGBs);
    // clone_VoxelNode(dest, chunk_octree_source);
    nodeDepth->value = source_node_depth->value;
    clone_depth_VoxelNode(dest, chunk_octree_source, max_depth, 0);
    colors_dest->length = colors_source->length;
    const int memory_length = sizeof(color_rgb) * colors_dest->length;
    colors_dest->value = memcpy(malloc(memory_length), colors_source->value, memory_length);
}*/

// a voxel at positionl (local to node, at depth), its deepest node's value
byte get_sub_node_voxel(const VoxelNode* node, byte3* positionl, byte depth) {
    if (!node) {
        return 0;
    }
    if (depth == 0 || !has_children_VoxelNode(node)) {
        return node->value;
    }
    depth--;
    byte dividor = octree_size(depth); // powers_of_two_byte[depth];
    byte3 positionn = (byte3) {
        positionl->x / dividor,
        positionl->y / dividor,
        positionl->z / dividor
    };
    byte i = byte3_octree_array_index(positionn);
    if (i >= 8) {
        zox_logw("[get_sub_node_voxel] Node Index OOB: %i - depth [%i] - positionl [%ix%ix%i] - positionn [%ix%ix%i] dividor [%i]", i, depth, positionl->x, positionl->y, positionl->z, positionn.x, positionn.y, positionn.z, dividor);
        return node->value;
    }
    byte3_modulus_byte(positionl, dividor); // leftover goes here
    VoxelNode* kids = get_children_VoxelNode(node);
    if (!kids) {
        zox_loge("node kids null!");
        return node->value;
    }
    return get_sub_node_voxel(&kids[i], positionl, depth);
}
