// corners this many blocks (or less) off touching count as touching (physics3_respond): a body lying near flat rests
//  on its face, not rocking from corner to corner
#ifndef physics3_patch
#define physics3_patch 0.05f
#endif

// a Balanced body turns this freely about its up from a contact: its feet's friction holds most of a graze's turn (pressed
//  into a wall it settles there, not spinning and grinding), a hard knock still turns it and its steering turns it back
//  - in the air too, it holds its heading itself: a block's corner clipped jumping turned it (and a first person view)
//    20 degrees in a frame (tst camera_walk)
#ifndef physics3_feet_grip
#define physics3_feet_grip 0.1f
#endif

// a body's Bounce answers only a landing faster than this (slower it settles, no endless hops)
#define physics3_bounce_min 0.6f

// a box's turn for a push at a body point (its frame): inverse inertia (a solid box, per unit mass) times the push
static inline float3 physics3_spin_for(const float3 half, const float3 r, const float3 push) {
    const float3 torque = float3_cross(r, push);
    return (float3) { torque.x * 3 / (half.y * half.y + half.z * half.z + 1e-6f),
        torque.y * 3 / (half.x * half.x + half.z * half.z + 1e-6f),
        torque.z * 3 / (half.x * half.x + half.y * half.y + 1e-6f) };
}

// a point of a body (its frame, from its centre) moving into a surface along `normal` (world): under 0 it is
static inline float physics3_into(const float4 rotation, const float3 r, const float3 n, const float3 velocity,
        const float3* omega) {
    const float3 spin = omega ? *omega : float3_zero;
    return float3_dot(float3_add(physics3_world_to_body(rotation, velocity), float3_cross(spin, r)), n);
}

// One contact's touching points (physics3_touching) stop moving into it, together: rigid body impulses per unit mass,
//  each point's summed over passes and never pulling (projected Gauss Seidel), bouncing back by `bounce`, sliding along
//  it otherwise; off the centre they turn the body (its Omega3D, in its frame, none without one)
//  - `grip`: how freely it turns about its own up (1 free): a character holds most of its heading (physics3_feet_grip)
static void physics3_impulses(const float4 rotation, const float3 half, const float3* points, const int count,
        const float3 normal, const float bounce, const float grip, float3* velocity, float3* omega) {
    const float3 n = physics3_world_to_body(rotation, normal);
    float pushed[8] = { 0 }, wanted[8];
    for (int k = 0; k < count; k++) {
        const float into = physics3_into(rotation, points[k], n, *velocity, omega);
        wanted[k] = into < 0 ? -bounce * into : 0;
    }
    for (int pass = 0; pass < 4; pass++) {
        for (int k = 0; k < count; k++) {
            float3 turn = omega ? physics3_spin_for(half, points[k], n) : float3_zero;
            turn.y *= grip;
            const float into = physics3_into(rotation, points[k], n, *velocity, omega);
            const float total = fmaxf(0, pushed[k] + (wanted[k] - into) / (1 + float3_dot(n, float3_cross(turn, points[k]))));
            const float impulse = total - pushed[k];
            pushed[k] = total;
            *velocity = float3_add(*velocity, float3_scale(normal, impulse));
            if (omega) {
                *omega = float3_add(*omega, float3_scale(turn, impulse));
            }
        }
    }
}

// a contact's touching corners (from the centre, in the body's frame): within physics3_patch of its deepest, over a
//  solid block for the terrain's (a ledge's edge isn't held up), its face's middle when none is
static int physics3_touching(collider_grid3* grid, const obb* body,
        const float4 rotation, const float3 n, const byte dynamic, float3 points[8]) {
    const float patch = physics3_patch * grid->scale;
    const float deepest = obb_reach(body, n);
    int count = 0;
    for (int k = 0; k < 8; k++) {
        const float3 corner = obb_corner(body, k);
        const float3 beyond = float3_sub(float3_add(body->centre, corner), float3_scale(n, patch));
        if (-float3_dot(corner, n) >= deepest - patch && (dynamic || collider_grid3_solid_at(grid, beyond))) {
            points[count++] = physics3_world_to_body(rotation, corner);
        }
    }
    if (!count) {
        points[count++] = physics3_world_to_body(rotation, float3_scale(n, -deepest));
    }
    return count;
}

// The contacts' response (doc/design/physics.md Rotations): bodies slide along what they hit, spin and tip from it and
//  settle onto their faces; bounce_lost_force (.x), landing what its landing keeps
void physics3_respond(collider_grid3* grid, const physics3_push* result,
        const obb* body, const float4 rotation, const float3 up, const float grip, const float landing, float3* velocity,
        float3* omega) {
    float3 points[8];
    for (int i = 0; i < result->count; i++) {
        const float3 n = result->normals[i];
        const int count = physics3_touching(grid, body, rotation, n, result->dynamic & (1 << i), points);
        const float bounce = fabsf(float3_dot(n, up)) > 0.7f ? landing : bounce_lost_force.x;
        physics3_impulses(rotation, body->half, points, count, n, bounce, grip, velocity, omega);
    }
}
