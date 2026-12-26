void calculate_frustum_corners_d3(
    const float4x4 view_projection_matrix,
    double3 *frustum)
{
    frustum[0] = (double3) { -1, -1, -1 };
    frustum[1] = (double3) { 1, -1, -1 };
    frustum[2] = (double3) { 1, 1, -1 };
    frustum[3] = (double3) { -1, 1, -1 };
    frustum[4] = (double3) { -1, -1, 1 };
    frustum[5] = (double3) { 1, -1, 1 };
    frustum[6] = (double3) { 1, 1, 1 };
    frustum[7] = (double3) { -1, 1, 1 };
    const float4x4 inv = float4x4_inverse_safe(view_projection_matrix);
    for (int i = 0; i < 8; i++) {
        const double4 corner = double4_from_double3(frustum[i], 1);
        const double4 world_corner = float4x4_multiply_double4(inv, corner);
        frustum[i] = double3_divide_double(
            (double3) { world_corner.x, world_corner.y, world_corner.z }, world_corner.w);
    }
}

void calculate_frustum_bounds_d3(
    const double3 *corners,
    float6 *bounds)
{
    bounds->x = bounds->z = bounds->u = FLT_MAX;
    bounds->y = bounds->w = bounds->v = -FLT_MAX;
    for (int i = 0; i < 8; i++) {
        if (corners[i].x < bounds->x) bounds->x = corners[i].x;
        if (corners[i].x > bounds->y) bounds->y = corners[i].x;
        if (corners[i].y < bounds->z) bounds->z = corners[i].y;
        if (corners[i].y > bounds->w) bounds->w = corners[i].y;
        if (corners[i].z < bounds->u) bounds->u = corners[i].z;
        if (corners[i].z > bounds->v) bounds->v = corners[i].z;
    }
}

void frustum_to_planes_d3(
    double3 *frustum,
    plane *planes)
{
    // Left (swap 3 and 4)
    planes[0] = calculate_plane_from_points_d3(frustum[0], frustum[4], frustum[3]);
    // Right (swap 2 and 1)
    planes[1] = calculate_plane_from_points_d3(frustum[5], frustum[1], frustum[2]);
    // Bottom (swap 1 and 0)
    planes[2] = calculate_plane_from_points_d3(frustum[4], frustum[0], frustum[1]);
    // Top (swap 6 and 7)
    planes[3] = calculate_plane_from_points_d3(frustum[3], frustum[7], frustum[6]);
    // Near (swap 2 and 3)
    planes[4] = calculate_plane_from_points_d3(frustum[1], frustum[3], frustum[2]);
    // Far (swap 6 and 5)
    planes[5] = calculate_plane_from_points_d3(frustum[7], frustum[5], frustum[6]);
}

// nearer its clip plane than this a camera draws unclipped, metres: the tilted near plane would pass through its eye, and
//  there's next to nothing between the two
#define camera_clip_least 0.05f

// the projection a camera draws with: its near plane laid on its CameraClip, if that's far enough from its eye
static inline float4x4 camera_clipped_projection(float4x4 projection, float4x4 transform, float4 clip) {
    const float4 local = float4x4_plane_to_local(transform, clip);
    return local.w < -camera_clip_least ? float4x4_clip_near(projection, local) : projection;
}

// what a camera sees: its frustum's corners, their box and the planes round them. Returns its view projection
//  - from its transform, so whoever culls by it needn't wait for its CameraPlanes (streaming/sys/frustum.c)
static inline float4x4 camera_frustum_get(const float4x4 transform, const float4x4 projection, double3* corners, float6* bounds, plane* planes) {
    const float4x4 view_projection = float4x4_multiply(float4x4_inverse(transform), projection);
    calculate_frustum_corners_d3(view_projection, corners);
    calculate_frustum_bounds_d3(corners, bounds);
    frustum_to_planes_d3(corners, planes);
    return view_projection;
}

// Calculates our camera to world matrix
//  - a CameraClip tilts only the matrix it draws with: the frustum its culling uses stays the whole view's
void view_projection_matrix_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_begin();
    zox_sys_in(TransformMatrix);
    zox_sys_in(ProjectionMatrix);
    zox_sys_out(ViewProjectionMatrix);
    zox_sys_out(FrustumCorners);
    zox_sys_out(Position3DBounds);
    zox_sys_out(CameraPlanes);
    zox_sys_in(CameraClip);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(TransformMatrix, transform);
        zox_sys_i(ProjectionMatrix, projection);
        zox_sys_o(ViewProjectionMatrix, vp_matrix);
        zox_sys_o(CameraPlanes, planes);
        zox_sys_o(FrustumCorners, corners);
        zox_sys_o(Position3DBounds, bounds);
        vp_matrix->value = camera_frustum_get(transform->value, projection->value, corners->value, &bounds->value, planes->value);
        if (CameraClip_) {
            vp_matrix->value = float4x4_multiply(float4x4_inverse(transform->value),
                camera_clipped_projection(projection->value, transform->value, CameraClip_[i].value));
        }
    }
    zox_sys_on_end();
} zoxd_system(view_projection_matrix_system);
