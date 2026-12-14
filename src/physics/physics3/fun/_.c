// Omega3D and Alpha3D are in the body's frame (omega3_system: rotation = rotation * delta),
// these turn a world space spin into the body's frame and back. Unit quaternions only.
static inline float3 physics3_world_to_body(const float4 rotation, const float3 world) {
    return float4_rotate_float3(float4_inverse(rotation), world);
}

static inline float3 physics3_body_to_world(const float4 rotation, const float3 body) {
    return float4_rotate_float3(rotation, body);
}

// adds a world space angular acceleration to a body (i.e. a hit, a spell pushing it around)
static inline void physics3_add_alpha_world(const float4 rotation, float3* alpha, const float3 world_alpha) {
    *alpha = float3_add(*alpha, physics3_world_to_body(rotation, world_alpha));
}

// up is against gravity, any direction (+y without any)
static inline float3 physics3_up(const float3 gravity) {
    const float length = float3_length(gravity);
    if (length <= 0) {
        return (float3) { 0, 1, 0 };
    }
    return float3_scale(gravity, -1 / length);
}

// the axis nearest up (0 x, 1 y, 2 z) and its sign along it: boxes against voxels have a floor on an axis
//  (gravity off any axis uses its biggest part), +y without any gravity
static inline byte physics3_up_axis(const float3 gravity, int* sign) {
    const float3 g = { float_abs(gravity.x), float_abs(gravity.y), float_abs(gravity.z) };
    if (g.x == 0 && g.y == 0 && g.z == 0) {
        *sign = 1;
        return 1;
    }
    const byte axis = g.x > g.y && g.x >= g.z ? 0 : (g.y >= g.z ? 1 : 2);
    const float along = axis == 0 ? gravity.x : (axis == 1 ? gravity.y : gravity.z);
    *sign = along > 0 ? -1 : 1;
    return axis;
}

// v without its part along up: a push along the ground under its gravity (walking on a wall or a ceiling)
static inline float3 physics3_flatten(const float3 v, const float3 up) {
    return float3_sub(v, float3_scale(up, float3_dot(v, up)));
}

// up as a step of one block, along the axis nearest it (physics3_up_axis): the block over one's head
static inline int3 physics3_up_block(const float3 gravity) {
    int sign = 1;
    const byte axis = physics3_up_axis(gravity, &sign);
    int3 up = int3_zero;
    *int3_axis(&up, axis) = sign;
    return up;
}

// a box's half extent along a direction (its radius rolling on a ground under that up)
static inline float physics3_half_along(const float3 half_extents, const float3 direction) {
    return float_abs(direction.x) * half_extents.x + float_abs(direction.y) * half_extents.y + float_abs(direction.z) * half_extents.z;
}

// spin that rolls a body of this radius over the ground (under up) without slipping:
// the point touching the ground stays still, w = up x v / radius, in world space
static inline float3 physics3_rolling_omega(const float3 velocity, const float3 up, const float radius) {
    if (radius <= 0) {
        return float3_zero;
    }
    return float3_scale(float3_cross(up, velocity), 1 / radius);
}

// a turn's rotation vector (its axis * its angle), the shorter way round: a spin's over a step (physics3_turn's inverse)
static inline float3 physics3_rotation_turn(float4 q) {
    const float sign = q.w < 0 ? -1 : 1;
    const float3 v = { q.x * sign, q.y * sign, q.z * sign };
    const float s = float3_length(v);
    if (s < 1e-6f) {
        return float3_scale(v, 2);
    }
    return float3_scale(v, 2 * atan2f(s, q.w * sign) / s);
}

// a box's inertia about its middle, each axis (its half sizes, its mass spread evenly): m (b² + c²) / 3
static inline float3 physics3_box_inertia(float mass, float3 half) {
    const float3 h = { half.x * half.x, half.y * half.y, half.z * half.z };
    return float3_scale((float3) { h.y + h.z, h.x + h.z, h.x + h.y }, mass / 3);
}

// a joint's turn kept within its limits: split into its twist about the joint's axis (JointAxis) and its swing off it,
//  the twist clamped to JointLimits (radians, min and max), the swing to JointCone (radians off the axis)
//  - a hinge (JointHinge: elbows, knees, fingers, ankles): its axis the bend's, its limits the bend, a small cone
//  - a ball (JointBall: shoulders, hips, the neck, wrists): its axis the part's line, its limits its twist, a wide cone
static inline float4 joint_limit(float4 q, float3 axis, float2 limits, float cone) {
    if (q.w < 0) {
        q = (float4) { -q.x, -q.y, -q.z, -q.w };
    }
    const float d = q.x * axis.x + q.y * axis.y + q.z * axis.z;
    float4 twist = { axis.x * d, axis.y * d, axis.z * d, q.w };
    const float length = sqrtf(twist.x * twist.x + twist.y * twist.y + twist.z * twist.z + twist.w * twist.w);
    twist = length > 1e-6f ? float4_multiply_float(twist, 1 / length) : quaternion_identity;
    const float4 swing = quaternion_rotate(q, quaternion_inverse(twist));
    // the twist's angle about the axis, signed
    const float angle = 2 * atan2f(twist.x * axis.x + twist.y * axis.y + twist.z * axis.z, twist.w);
    const float clamped = clampf(angle, limits.x, limits.y);
    const float3 swing_vector = physics3_rotation_turn(swing);
    const float swing_angle = float3_length(swing_vector);
    const float4 swing_clamped = swing_angle > cone ?
        quaternion_from_axis_angle(float3_scale(swing_vector, 1 / swing_angle), cone) : swing;
    return quaternion_rotate(swing_clamped, quaternion_from_axis_angle(axis, clamped));
}
