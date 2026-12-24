// Stripes: count upright lines painted down the front (+z) of what's solid in a box (pp the corner, ps its size)
//  - each paints the first solid voxel met from the front at every height, so it follows a surface that steps in and out
//  - spread evenly over the box's width with a gap at each side, width voxels wide; never paints air
//  - returns how many it painted (tst model_nodes)
int voctree_stripes(VoxelNode* voctree, byte depth, byte value, byte3 pp, byte3 ps, byte count, byte width) {
    const int length = octree_size(depth);
    const int3 end = { int_min(pp.x + ps.x, length), int_min(pp.y + ps.y, length), int_min(pp.z + ps.z, length) };
    int painted = 0;
    for (int i = 1; i <= count; i++) {
        const int left = pp.x + (ps.x * i) / (count + 1) - width / 2;
        for (int x = int_max(pp.x, left); x < int_min(left + width, end.x); x++) {
            for (int y = pp.y; y < end.y; y++) {
                for (int z = end.z - 1; z >= pp.z; z--) {
                    const byte3 position = { x, y, z };
                    if (getv_VoxelNode(voctree, depth, position)) {
                        set_voxel_safe(voctree, depth, position, value);
                        painted++;
                        break;
                    }
                }
            }
        }
    }
    return painted;
}
