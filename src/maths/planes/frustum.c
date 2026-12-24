// Remember: So i finally gett  it, we have 6 planes, normal + distance are their formula
// A normal is direction plane faces, distance is from origin, you can draw this actually
// we have 6, they overlap, but they should all be forming a shape, facing out? idk
// Our check checks if the bounding box intersects with every plane, well checks the side it's on
// if it's not on every side, it's in middle, i.e. inside the cage / frustum shape
// we need to draw these planes. we can get their overlapping 8 points?
// return float3_dot(p.normal, point) >= p.distance;

// Returns 1 if the point is outside the plane
static inline byte is_outside_plane(const plane p, const float3 point) {
    // Positive distance means point is in direction of normal
    return (float3_dot(p.normal, point) - p.distance) > frustum_epsilon;
}

// a sphere partly or wholly inside 6 planes (a camera's, CameraPlanes: their normals face in)
static inline byte is_sphere_in_frustum(const plane* planes, float3 center, float radius) {
    for (int i = 0; i < 6; i++) {
        if (float3_dot(planes[i].normal, center) - planes[i].distance < -radius) {
            return 0;
        }
    }
    return 1;
}

// a view projection's 6 planes, normals in (as is_sphere_in_frustum's): its clip space's edges (x, y, z within w), a
//  point times it (row vectors, the model then it) in clip space
static inline void planes_from_view_projection(float4x4 m, plane* planes) {
    const float4 w = { m.x.w, m.y.w, m.z.w, m.w.w };
    const float4 axes[3] = { { m.x.x, m.y.x, m.z.x, m.w.x }, { m.x.y, m.y.y, m.z.y, m.w.y }, { m.x.z, m.y.z, m.z.z, m.w.z } };
    for (int i = 0; i < 6; i++) {
        const float sign = i % 2 ? -1 : 1;
        const float4 a = axes[i / 2];
        const float3 normal = { w.x + sign * a.x, w.y + sign * a.y, w.z + sign * a.z };
        const float length = float3_length(normal);
        const float inverse = length > 0 ? 1 / length : 0;
        planes[i] = (plane) { float3_scale(normal, inverse), -(w.w + sign * a.w) * inverse };
    }
}

// checks if any part of bounds is inside 6 planes

byte is_in_frustum(const plane *planes, bounds b, byte inwards) {
    // Precompute the 8 corners of the bounding box
    float3 corners[8];
    corners[0] = float3_add(b.center, (float3){-b.extents.x, -b.extents.y, -b.extents.z});
    corners[1] = float3_add(b.center, (float3){-b.extents.x, -b.extents.y,  b.extents.z});
    corners[2] = float3_add(b.center, (float3){-b.extents.x,  b.extents.y, -b.extents.z});
    corners[3] = float3_add(b.center, (float3){-b.extents.x,  b.extents.y,  b.extents.z});
    corners[4] = float3_add(b.center, (float3){ b.extents.x, -b.extents.y, -b.extents.z});
    corners[5] = float3_add(b.center, (float3){ b.extents.x, -b.extents.y,  b.extents.z});
    corners[6] = float3_add(b.center, (float3){ b.extents.x,  b.extents.y, -b.extents.z});
    corners[7] = float3_add(b.center, (float3){ b.extents.x,  b.extents.y,  b.extents.z});

    // For each plane, if all corners are outside, reject the box
    for (byte i = 0; i < 6; i++) {
        byte all_outside = 1;
        for (byte c = 0; c < 8; c++) {
            if (inwards && is_outside_plane(planes[i], corners[c])) {
                all_outside = 0;
                break;
            } else if (!inwards && !is_outside_plane(planes[i], corners[c])) {
                all_outside = 0;
                break;
            }
        }
        if (all_outside) {
            return 0; // outside frustum
        }
    }
    return 1; // inside or intersecting
}

// what an eye behind it sees through it, as a frustum's planes (is_sphere_in_frustum): its four sides, and its front (twice)
static inline void quad3_window_planes(const quad3* q, float3 eye, plane* planes) {
    const float2 corners[4] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } };
    for (int i = 0; i < 4; i++) {
        const float2 a = corners[i], b = corners[(i + 1) % 4];
        const float3 one = float3_sub(quad3_world(q, (float3) { a.x * q->half.x, a.y * q->half.y, 0 }), eye);
        const float3 two = float3_sub(quad3_world(q, (float3) { b.x * q->half.x, b.y * q->half.y, 0 }), eye);
        float3 normal = float3_normalize(float3_cross(one, two));
        if (float3_dot(normal, float3_sub(q->position, eye)) < 0) {
            normal = float3_scale(normal, -1);
        }
        planes[i] = (plane) { normal, float3_dot(normal, eye) };
    }
    const float3 front = quad3_normal(q);
    planes[4] = planes[5] = (plane) { front, float3_dot(front, q->position) };
}
