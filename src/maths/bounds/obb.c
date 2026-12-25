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

// how far a point's off it (under 0: in it), the nearest place on its surface and the way out there (unit)
static inline float obb_surface(const obb* b, const float3 point, float3* surface, float3* normal) {
    const float3 d = float3_sub(point, b->centre);
    const float on[3] = { float3_dot(d, b->axes[0]), float3_dot(d, b->axes[1]), float3_dot(d, b->axes[2]) };
    const float half[3] = { b->half.x, b->half.y, b->half.z };
    float3 out = float3_zero;
    float shallowest = -1e9f;
    byte face = 0;
    for (byte i = 0; i < 3; i++) {
        const float past = fabsf(on[i]) - half[i];
        if (past > 0) {
            out = float3_add(out, float3_scale(b->axes[i], on[i] > 0 ? past : -past));
        }
        if (past > shallowest) {
            shallowest = past;
            face = i;
        }
    }
    const float distance = float3_length(out);
    if (distance > 1e-6f) {
        *normal = float3_scale(out, 1 / distance);
        *surface = float3_sub(point, out);
        return distance;
    }
    *normal = float3_scale(b->axes[face], on[face] < 0 ? -1 : 1);
    *surface = float3_sub(point, float3_scale(*normal, shallowest));
    return shallowest;
}

// where a line from its middle comes out of it: the place on its surface and that face's way out
static inline float3 obb_way_out(const obb* b, const float3 way, float3* normal) {
    const float half[3] = { b->half.x, b->half.y, b->half.z };
    float nearest = 1e9f;
    *normal = b->axes[1];
    for (byte i = 0; i < 3; i++) {
        const float along = float3_dot(way, b->axes[i]);
        if (fabsf(along) > 1e-6f && half[i] / fabsf(along) < nearest) {
            nearest = half[i] / fabsf(along);
            *normal = float3_scale(b->axes[i], along < 0 ? -1 : 1);
        }
    }
    return nearest < 1e9f ? float3_add(b->centre, float3_scale(way, nearest)) : b->centre;
}

// its face most along a way: its corners in order round it, returns how much along
static inline float obb_face(const obb* b, const float3 way, float3 corners[4], float3* normal) {
    const float half[3] = { b->half.x, b->half.y, b->half.z };
    byte face = 0;
    for (byte i = 1; i < 3; i++) {
        face = fabsf(float3_dot(b->axes[i], way)) > fabsf(float3_dot(b->axes[face], way)) + 1e-4f ? i : face;
    }
    const byte u = (face + 1) % 3, v = (face + 2) % 3;
    *normal = float3_scale(b->axes[face], float3_dot(b->axes[face], way) < 0 ? -1 : 1);
    const float3 middle = float3_add(b->centre, float3_scale(*normal, half[face]));
    for (byte i = 0; i < 4; i++) {
        const float along_u = i == 1 || i == 2 ? half[u] : -half[u], along_v = i > 1 ? half[v] : -half[v];
        corners[i] = float3_add(middle, float3_add(float3_scale(b->axes[u], along_u), float3_scale(b->axes[v], along_v)));
    }
    return float3_dot(*normal, way);
}

// where two boxes touch (obb_contact's normal, a's way out of b): up to 8 points, each how deep, those within `margin` of it
//  - the face of one most along the normal, the other's face to it cut to its edges
static inline int obb_touching(const obb* a, const obb* b, const float3 normal, const float margin, float3 points[8], float depths[8]) {
    float3 flat[4], cut[16], next[16], out, other;
    const byte on_a = obb_face(a, float3_scale(normal, -1), flat, &out) > obb_face(b, normal, flat, &out) + 1e-3f;
    const float3 way = on_a ? float3_scale(normal, -1) : normal;
    obb_face(on_a ? a : b, way, flat, &out);
    obb_face(on_a ? b : a, float3_scale(out, -1), cut, &other);
    int count = 4;
    for (byte edge = 0; edge < 4 && count; edge++) {
        // in past this edge of the face: the way from the edge before it
        const float3 in = float3_sub(flat[(edge + 2) % 4], flat[(edge + 1) % 4]);
        const float most = float3_dot(in, flat[edge]);
        int kept = 0;
        for (int i = 0; i < count; i++) {
            const float3 p = cut[i], q = cut[(i + 1) % count];
            const float dp = float3_dot(in, p) - most, dq = float3_dot(in, q) - most;
            if (dp >= 0) {
                next[kept++] = p;
            }
            if ((dp >= 0) != (dq >= 0)) {
                next[kept++] = float3_add(p, float3_scale(float3_sub(q, p), dp / (dp - dq)));
            }
        }
        count = kept;
        memcpy(cut, next, sizeof(float3) * count);
    }
    int found = 0;
    for (int i = 0; i < count && found < 8; i++) {
        const float depth = float3_dot(float3_sub(flat[0], cut[i]), out);
        if (depth > -margin) {
            points[found] = cut[i];
            depths[found++] = depth;
        }
    }
    return found;
}

// where a line from one point to another first goes in it: how far along (0 to 1) and the way out there; 0 if it doesn't,
//  or begins in it
static inline byte obb_ray(const obb* b, const float3 from, const float3 to, float* along, float3* normal) {
    const float3 d = float3_sub(from, b->centre), way = float3_sub(to, from);
    const float half[3] = { b->half.x, b->half.y, b->half.z };
    float in = -1, out = 1;
    for (byte i = 0; i < 3; i++) {
        const float at = float3_dot(d, b->axes[i]), goes = float3_dot(way, b->axes[i]);
        if (fabsf(goes) < 1e-9f) {
            if (fabsf(at) > half[i]) {
                return 0;
            }
            continue;
        }
        const float side = goes > 0 ? -1 : 1;
        const float enters = (side * half[i] - at) / goes, leaves = (-side * half[i] - at) / goes;
        if (enters > in) {
            in = enters;
            *normal = float3_scale(b->axes[i], side);
        }
        out = fminf(out, leaves);
    }
    *along = in;
    return in >= 0 && in <= out;
}
