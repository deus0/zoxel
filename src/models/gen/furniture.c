// Furniture models, bigger than a block: a model's cube is two blocks a side (a lamp's four) (doc/plans/multi_block_vox.md)
//  - a block is half the model's length, u is a 16th of a block: shapes are in u, so any depth works
//  - both sit in the cube's low corner: the base block is x, y, z from 0, the model grows from it

// voxels from min up to max (not including max), clipped to the model
static inline void furniture_fill(VoxelNode* node, byte depth, int3 min, int3 max, byte voxel) {
    const int size = octree_size(depth);
    for (int x = min.x < 0 ? 0 : min.x; x < max.x && x < size; x++)
    for (int y = min.y < 0 ? 0 : min.y; y < max.y && y < size; y++)
    for (int z = min.z < 0 ? 0 : min.z; z < max.z && z < size; z++) {
        set_VoxelNode(node, depth, (byte3) { x, y, z }, voxel);
    }
}

// a chest's lid mask on a copy of its one model (a placed chest's vox cloned, vodes/chests): the other part cleared,
//  so its body and lid are always the model's own voxels, split at chest_lid_y (bands, latch and rim cut there)
void chest_mask_part(VoxelNode* node, byte depth, byte part) {
    const int block = octree_size(depth), u = block / 16 ? block / 16 : 1;
    if (part == chest_part_body) {
        furniture_fill(node, depth, (int3) { 0, chest_lid_y * u, 0 }, int3_single(block), 0);
    } else {
        furniture_fill(node, depth, int3_zero, (int3) { block, chest_lid_y * u, block }, 0);
    }
}
