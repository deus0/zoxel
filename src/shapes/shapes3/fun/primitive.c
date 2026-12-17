// Coordinates here are relative to a primitive's centre, so the sides of
// its bounding box are at -1 and 1 on each axis.
byte shape3_primitive_contains(byte kind, float3 point) {
    if (fabsf(point.x) > 1 || fabsf(point.y) > 1 || fabsf(point.z) > 1) {
        return 0;
    }
    const float radial = point.x * point.x + point.z * point.z;
    switch (kind) {
    case shape3_ellipsoid:
        return radial + point.y * point.y <= 1;
    case shape3_cylinder:
        return radial <= 1;
    case shape3_cone: {
        const float radius = (1 - point.y) * 0.5f;
        return radial <= radius * radius;
    }
    default:
        return 1;
    }
}

// Existing centred voxel fills use half-voxel radii and integer coordinates.
// Keep the exact edge rule while sharing its geometry with other consumers.
typedef struct {
    uint64_t yz, xz, xy, volume;
} Shape3VoxelEllipsoid;

static inline Shape3VoxelEllipsoid shape3_voxel_ellipsoid(byte3 size) {
    const uint64_t x = 2 * (size.x / 2) + 1;
    const uint64_t y = 2 * (size.y / 2) + 1;
    const uint64_t z = 2 * (size.z / 2) + 1;
    return (Shape3VoxelEllipsoid) { y * y * z * z, x * x * z * z, x * x * y * y, x * x * y * y * z * z };
}

static inline byte shape3_voxel_ellipsoid_contains(Shape3VoxelEllipsoid ellipsoid, int3 offset) {
    const int64_t x = 2 * offset.x, y = 2 * offset.y, z = 2 * offset.z;
    return (uint64_t) (x * x) * ellipsoid.yz + (uint64_t) (y * y) * ellipsoid.xz +
        (uint64_t) (z * z) * ellipsoid.xy <= ellipsoid.volume;
}
