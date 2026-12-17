// fills an ellipsoid: centre ± size / 2 a side (2r + 1 voxels across)
//  - radii are half a voxel more than size / 2 (r + 0.5): the poles are caps, not a lone voxel poking out
//      (tst model_nodes), and it stays inside centre ± r
//  - doubled coordinates, so whole numbers: (2d / (2r + 1))² summed <= 1, 64 bit (255^6 overflows 32)
void voctree_fill_ellipsoid(VoxelNode* voctree, byte ndepth, byte value, byte3 center, byte3 size) {
    const short length = octree_size(ndepth);
    const Shape3VoxelEllipsoid ellipsoid = shape3_voxel_ellipsoid(size);
    byte3 p;
    for (p.x = 0; p.x < length; p.x++)
    for (p.y = 0; p.y < length; p.y++)
    for (p.z = 0; p.z < length; p.z++) {
        const int3 offset = { (int) p.x - center.x, (int) p.y - center.y, (int) p.z - center.z };
        if (!shape3_voxel_ellipsoid_contains(ellipsoid, offset)) {
            continue;
        }
        set_voxel_safe(voctree, ndepth, p, value);
    }
}
