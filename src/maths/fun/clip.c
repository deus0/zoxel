// Planes as a float4: xyz the normal, w so a point's distance on the normal's side is dot(xyz, point) + w
//  - and through matrices, for drawing only what's on one side (a portal's way out, a body half through)

// a plane as what a matrix moves sees it: a point's distance to it before the matrix is the moved one's to the plane
static inline float4 float4x4_plane_to_local(float4x4 m, float4 p) {
    return (float4) { float4_dot(m.x, p), float4_dot(m.y, p), float4_dot(m.z, p), float4_dot(m.w, p) };
}

// how far ahead of the eye a pixel is, from its depth, whatever plane the projection's near one is laid on: with its place
//  on the screen x y and its depth z (all -1 to 1), w / (z - (x * plane x + y * plane y + plane z))
static inline float4 float4x4_depth_plane(float4x4 projection) {
    const float x = projection.x.z / projection.x.x, y = projection.y.z / projection.y.y;
    return (float4) { x, y, x * projection.z.x + y * projection.z.y - projection.z.z, projection.w.z };
}

// the same, for a shader to work depth out from a point's own distance: its clip z is dot(this, (clip x, clip y, clip w, 1))
//  - a matrix's z and w each round by the size of the world's coordinates in it, each its own way: far out two things a
//    centimetre apart swapped places (doc/modules/maths.md). From w alone they can't
//  - all 0 for a projection without perspective: its w says nothing
static inline float4 float4x4_depth_from_w(float4x4 projection) {
    return projection.z.w == -1 && !projection.w.w ? float4x4_depth_plane(projection) : float4_zero;
}

// a gl projection with its near plane laid on any plane (in view space, facing away from the eye, the eye behind it):
//  what's on the eye's side is clipped, everything lands where it did on the screen, depth still orders what's left
//  (Lengyel's oblique near plane). Its far plane tilts too, never into what the old one kept
static inline float4x4 float4x4_clip_near(float4x4 projection, float4 p) {
    const float4 corner = {
        ((p.x > 0) - (p.x < 0) + projection.z.x) / projection.x.x,
        ((p.y > 0) - (p.y < 0) + projection.z.y) / projection.y.y,
        -1,
        (1 + projection.z.z) / projection.w.z
    };
    const float along = float4_dot(p, corner);
    if (along <= 0) {
        return projection;  // it leaves nothing to see
    }
    const float4 row = float4_multiply_float(p, 2 / along);
    projection.x.z = row.x - projection.x.w;
    projection.y.z = row.y - projection.y.w;
    projection.z.z = row.z - projection.z.w;
    projection.w.z = row.w - projection.w.w;
    return projection;
}
