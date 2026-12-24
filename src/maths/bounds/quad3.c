// A flat rectangle anywhere in the world: a doorway, a window, a screen
//  - +z out of its front, +y up it, +x across it
typedef struct {
    float3 position;    // its middle
    float4 rotation;
    float2 half;        // half its width and height
} quad3;

static inline float3 quad3_normal(const quad3* q) {
    return float4_rotate_float3(q->rotation, (float3) { 0, 0, 1 });
}

// a point as the quad sees it: z in front of it, x and y across it
static inline float3 quad3_local(const quad3* q, float3 point) {
    return float4_rotate_float3(quaternion_inverse(q->rotation), float3_sub(point, q->position));
}

static inline float3 quad3_world(const quad3* q, float3 local) {
    return float3_add(q->position, float4_rotate_float3(q->rotation, local));
}

// moved along itself until its edges are on a grid through 0, `step` apart: one that faces along an axis, its up along another
static inline quad3 quad3_snap(const quad3* q, float step) {
    const float3 axes[2] = { float4_rotate_float3(q->rotation, (float3) { 1, 0, 0 }), float4_rotate_float3(q->rotation, (float3) { 0, 1, 0 }) };
    const float halves[2] = { q->half.x, q->half.y };
    quad3 snapped = *q;
    for (int i = 0; i < 2; i++) {
        const float edge = float3_dot(q->position, axes[i]) - halves[i];
        snapped.position = float3_add(snapped.position, float3_scale(axes[i], roundf(edge / step) * step - edge));
    }
    return snapped;
}

// how far a point is from any of it
static inline float quad3_distance(const quad3* q, float3 point) {
    const float3 local = quad3_local(q, point);
    return float3_length((float3) { float_max(0, fabsf(local.x) - q->half.x), float_max(0, fabsf(local.y) - q->half.y), local.z });
}

// its plane, facing out of its front: xyz the normal, w so that a point's distance in front is dot(xyz, point) + w
static inline float4 quad3_plane(const quad3* q) {
    const float3 n = quad3_normal(q);
    return (float4) { n.x, n.y, n.z, -float3_dot(n, q->position) };
}

// where a way from one point to another crosses it, front to back, inside its edges: how far along (0 to 1), -1 if not
static inline float quad3_crossing(const quad3* q, float3 from, float3 to) {
    const float3 a = quad3_local(q, from), b = quad3_local(q, to);
    if (a.z < 0 || b.z >= 0) {
        return -1;
    }
    const float t = a.z / (a.z - b.z);
    return fabsf(a.x + (b.x - a.x) * t) <= q->half.x && fabsf(a.y + (b.y - a.y) * t) <= q->half.y ? t : -1;
}

// In at one quad's front and out of another's: the turn between them (a half turn about their up in the middle), which
//  carries rotations, directions and velocities, and with their places (quad3_carry) points
static inline float4 quad3_turn(const quad3* in, const quad3* out) {
    return quaternion_rotate(quaternion_rotate(out->rotation, (float4) { 0, 1, 0, 0 }), quaternion_inverse(in->rotation));
}

static inline float3 quad3_carry(const quad3* in, const quad3* out, float3 point) {
    return float3_add(out->position, float4_rotate_float3(quad3_turn(in, out), float3_sub(point, in->position)));
}

// the same as a matrix, after a thing's own: it as it is on the other side
static inline float4x4 quad3_carry_matrix(const quad3* in, const quad3* out) {
    return float4x4_transform(quad3_carry(in, out, float3_zero), quad3_turn(in, out));
}
