// a capsule moved on a grid of heights (colliders3): its frame's move redone in steps of its radius when longer, pushed out
//  up to 3 times a step, no speed left into what it hit, on the ground if that's 45 degrees or less
static void physics3_clip_into(float3* vector, float3 normal) {
    const float into = float3_dot(*vector, normal);
    if (into < 0) {
        *vector = float3_sub(*vector, float3_scale(normal, into));
    }
}

static byte physics3_resolve_capsule(collider_heights3 grid, float radius, float half_axis, float3* centre,
    float3* velocity, float3* step, float3* support) {
    const float walkable_y = 0.70710677f;
    const float3 axis = { 0, half_axis, 0 };
    byte grounded = 0;
    for (int i = 0; i < 3; i++) {
        float3 push, normal;
        if (!collider_capsule_push(grid.heights, grid.cells, grid.size, float3_sub(*centre, axis),
            float3_add(*centre, axis), radius, &push, &normal)) {
            break;
        }
        *centre = float3_add(*centre, push);
        physics3_clip_into(velocity, normal);
        physics3_clip_into(step, normal);
        if (normal.y >= walkable_y) {
            grounded = 1;
            *support = normal;
        }
    }
    const float surface = collider_height_at(grid.heights, grid.cells, grid.size, centre->x, centre->z);
    const float bottom = centre->y - half_axis - radius;
    if (bottom < surface) {
        centre->y += surface - bottom;
        const float3 normal = collider_height_normal(grid.heights, grid.cells, grid.size, centre->x, centre->z);
        physics3_clip_into(velocity, normal);
        physics3_clip_into(step, normal);
        if (normal.y >= walkable_y) {
            grounded = 1;
            *support = normal;
        }
    }
    return grounded;
}

byte physics3_move_capsule(collider_heights3 grid, float radius, float half_axis, float dt,
    float3* centre, float3* velocity, float3* support) {
    const float3 move = float3_scale(*velocity, dt);
    const float distance = float3_length(move);
    float3 step = float3_zero;
    byte grounded = 0;
    if (distance > radius) {
        const int steps = (int) ceilf(distance / radius);
        step = float3_scale(move, 1.0f / steps);
        *centre = float3_sub(*centre, move);
        for (int i = 0; i < steps; i++) {
            *centre = float3_add(*centre, step);
            grounded = physics3_resolve_capsule(grid, radius, half_axis, centre, velocity, &step, support);
        }
    } else {
        grounded = physics3_resolve_capsule(grid, radius, half_axis, centre, velocity, &step, support);
    }
    return grounded;
}

// Static friction on walkable ground cancels the tangential velocity added by gravity this frame.
void physics3_hold_slope(float3* velocity, float3 gravity, float3 support, byte was_grounded, float dt) {
    const physics_step drag = physics_step_new(was_grounded ? ground_friction3 : air_friction3, dt);
    const float3 tangent = float3_sub(gravity, float3_scale(support, float3_dot(gravity, support)));
    *velocity = float3_sub(*velocity, float3_scale(tangent, drag.g));
}
