// An oriented box: its centre, its axes (turned, unit) and half its size along each (doc/design/physics.md Colliders)
typedef struct {
    float3 centre;
    float3 axes[3];
    float3 half;
} obb;

static inline obb obb_new(const float3 centre, const float4 rotation, const float3 half) {
    return (obb) { centre, { float4_rotate_float3(rotation, (float3) { 1, 0, 0 }),
        float4_rotate_float3(rotation, (float3) { 0, 1, 0 }), float4_rotate_float3(rotation, (float3) { 0, 0, 1 }) }, half };
}

// an axis aligned box (a block)
static inline obb obb_aligned(const float3 centre, const float3 half) {
    return (obb) { centre, { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } }, half };
}

// is a point in it
static inline byte obb_contains(const obb* b, const float3 point) {
    const float3 d = float3_sub(point, b->centre);
    return fabsf(float3_dot(d, b->axes[0])) <= b->half.x && fabsf(float3_dot(d, b->axes[1])) <= b->half.y &&
        fabsf(float3_dot(d, b->axes[2])) <= b->half.z;
}

// half its length along a unit direction
static inline float obb_reach(const obb* b, const float3 n) {
    return fabsf(float3_dot(b->axes[0], n)) * b->half.x + fabsf(float3_dot(b->axes[1], n)) * b->half.y +
        fabsf(float3_dot(b->axes[2], n)) * b->half.z;
}

// the half extents of the axis aligned box round it
static inline float3 obb_bounds(const obb* b) {
    return (float3) { obb_reach(b, (float3) { 1, 0, 0 }), obb_reach(b, (float3) { 0, 1, 0 }), obb_reach(b, (float3) { 0, 0, 1 }) };
}

// a corner (0 to 7), relative to its centre
static inline float3 obb_corner(const obb* b, const int k) {
    return float3_add(float3_add(float3_scale(b->axes[0], k & 1 ? b->half.x : -b->half.x),
        float3_scale(b->axes[1], k & 2 ? b->half.y : -b->half.y)), float3_scale(b->axes[2], k & 4 ? b->half.z : -b->half.z));
}

// overlap along one axis, a's way out on it in *n (0 or less: apart)
static inline float obb_overlap_on(const obb* a, const obb* b, const float3 d, float3* n) {
    const float along = float3_dot(d, *n);
    if (along < 0) {
        *n = float3_scale(*n, -1);
    }
    return obb_reach(a, *n) + obb_reach(b, *n) - fabsf(along);
}

// the i-th axis they can be apart along: the 6 face axes, then their 9 edge crosses; 0 for parallel edges, a face axis
//  covers those
static inline byte obb_axis(const obb* a, const obb* b, const int i, float3* n) {
    *n = i < 3 ? a->axes[i] : i < 6 ? b->axes[i - 3] : float3_cross(a->axes[(i - 6) / 3], b->axes[(i - 6) % 3]);
    const float length = float3_length(*n);
    if (length < 1e-3f) {
        return 0;
    }
    *n = float3_scale(*n, 1 / length);
    return 1;
}

// separating axis test: 1 when they overlap, with the way out for a (unit, away from b) and how deep it's in along it
//  - the face axes, then the edges, an edge only when clearly shallower (a face is steadier)
static inline byte obb_contact(const obb* a, const obb* b, float3* normal, float* depth) {
    const float3 d = float3_sub(a->centre, b->centre);
    float best = 1e9f;
    for (int i = 0; i < 15; i++) {
        float3 n;
        if (!obb_axis(a, b, i, &n)) {
            continue;
        }
        const float overlap = obb_overlap_on(a, b, d, &n);
        if (overlap <= 0) {
            return 0;
        }
        if (i < 6 ? overlap < best : overlap < best * 0.95f - 0.001f) {
            best = overlap;
            *normal = n;
        }
    }
    *depth = best;
    return 1;
}

// those axes and both boxes' reach along each, worked out once for a box against many of one size and turn (cells)
typedef struct {
    float3 axes[15];
    float reach[15];
    byte faces, count;      // the faces' come first; 0 until they're worked out
} obb_axes;

// none of its axes turned off the world's
static inline byte obb_is_aligned(const obb* b) {
    return b->axes[0].x == 1 && b->axes[0].y == 0 && b->axes[0].z == 0 && b->axes[1].x == 0 && b->axes[1].y == 1 &&
        b->axes[1].z == 0 && b->axes[2].x == 0 && b->axes[2].y == 0 && b->axes[2].z == 1;
}

// two boxes not turned have 3 axes, the others are the same ones again
static inline obb_axes obb_axes_new(const obb* a, const obb* b) {
    obb_axes to;
    const int most = obb_is_aligned(a) && obb_is_aligned(b) ? 3 : 15;
    to.count = to.faces = 0;
    for (int i = 0; i < most; i++) {
        float3 n;
        if (!obb_axis(a, b, i, &n)) {
            continue;
        }
        to.axes[to.count] = n;
        to.reach[to.count++] = obb_reach(a, n) + obb_reach(b, n);
        to.faces += i < 6;
    }
    return to;
}

// obb_contact by its axes, `d` from b's centre to a's: the same answer
static inline byte obb_axes_contact(const obb_axes* to, const float3 d, float3* normal, float* depth) {
    float best = 1e9f;
    for (int i = 0; i < to->count; i++) {
        const float along = float3_dot(d, to->axes[i]);
        const float overlap = to->reach[i] - fabsf(along);
        if (overlap <= 0) {
            return 0;
        }
        if (i < to->faces ? overlap < best : overlap < best * 0.95f - 0.001f) {
            best = overlap;
            *normal = along < 0 ? float3_scale(to->axes[i], -1) : to->axes[i];
        }
    }
    *depth = best;
    return 1;
}
