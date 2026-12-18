// fills a round primitive (shape3_ellipsoid, shape3_cylinder, shape3_cone) around its centre: centre ± size / 2 a
//  side (2r + 1 voxels across), the voxels inside its box only
//  - radii are half a voxel more than size / 2 (r + 0.5): the poles are caps, not a lone voxel poking out
//      (tst model_nodes), and it stays inside centre ± r
//  - an ellipsoid in doubled coordinates, so whole numbers: (2d / (2r + 1))² summed <= 1, 64 bit (255^6 overflows 32)
//  - a cylinder or cone along y (the cone narrowing to +y, its tip a voxel): shape3_primitive_contains, the realm's
//      definitions' geometry, at the same half voxel radii (tst model_nodes)
void voctree_fill_round(VoxelNode* voctree, byte ndepth, byte value, byte kind, byte3 center, byte3 size) {
    const int length = octree_size(ndepth);
    const Shape3VoxelEllipsoid ellipsoid = shape3_voxel_ellipsoid(size);
    const int3 radius = { size.x / 2, size.y / 2, size.z / 2 };
    const float3 across = { 2 * radius.x + 1, 2 * radius.y + 1, 2 * radius.z + 1 };
    const int3 lower = { int_max(0, center.x - radius.x), int_max(0, center.y - radius.y), int_max(0, center.z - radius.z) };
    const int3 upper = { int_min(length - 1, center.x + radius.x), int_min(length - 1, center.y + radius.y),
        int_min(length - 1, center.z + radius.z) };
    for (int x = lower.x; x <= upper.x; x++)
    for (int y = lower.y; y <= upper.y; y++)
    for (int z = lower.z; z <= upper.z; z++) {
        const int3 offset = { x - center.x, y - center.y, z - center.z };
        const byte inside = kind == shape3_ellipsoid ? shape3_voxel_ellipsoid_contains(ellipsoid, offset) :
            shape3_primitive_contains(kind, (float3) { 2 * offset.x / across.x, 2 * offset.y / across.y,
                2 * offset.z / across.z });
        if (inside) {
            set_voxel_safe(voctree, ndepth, (byte3) { x, y, z }, value);
        }
    }
}

void voctree_fill_ellipsoid(VoxelNode* voctree, byte ndepth, byte value, byte3 center, byte3 size) {
    voctree_fill_round(voctree, ndepth, value, shape3_ellipsoid, center, size);
}
