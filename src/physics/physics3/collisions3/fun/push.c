#define physics3_contacts_max 4

// a push-out: how far, whether it stood on something, and each contact's way out, how deep, and the body's point in
//  it, deepest first (for the velocity's and the spin's response, physics3_respond)
typedef struct {
    float3 correction;
    byte hit_ground;
    byte count;
    float3 normals[physics3_contacts_max];
    float depths[physics3_contacts_max];
    byte dynamic;   // a bit per contact: against a moving body's box, not the terrain's blocks
} physics3_push;

// Pushes a body's box out of the solid blocks it overlaps, the deepest contact first, along each contact's way out
//  (a turned body by its own sides, not the axis aligned box round it). Returns the push, it moves nothing itself.
//  - the last contact is kept for its floor: two walls facing each other push it to and fro till there are none left, it
//    sank into the floor between them, not Grounded, and couldn't jump (tst tight_gap)
physics3_push physics3_push_out(collider_grid3* grid, obb body, float3 up) {
    physics3_push result = { 0 };
    float3 normal;
    float depth;
    while (result.count < physics3_contacts_max) {
        const byte last = result.count == physics3_contacts_max - 1 && !result.hit_ground;
        if (!collider_grid3_deepest(grid, &body, last ? &up : NULL, &normal, &depth)) {
            break;
        }
        const float3 push = float3_scale(normal, depth);
        body.centre = float3_add(body.centre, push);
        result.correction = float3_add(result.correction, push);
        result.normals[result.count] = normal;
        result.depths[result.count] = depth;
        result.count++;
        if (float3_dot(normal, up) > 0.7f) {
            result.hit_ground = 1; // standing on the top face of a block (top: against gravity)
        }
    }
    return result;
}

// Moving solid bodies (a swung door): the body's box against theirs (round its ColliderOffset), turned as they are now,
//  pushed out along the way out (obb_contact), each contact added to the result for the response
void physics3_push_moving(ecs* world, entity e, obb* body, const float3 up, physics3_push* result) {
    iter it = zox_each_id(world, zox_id(DynamicCollider));
    while (zox_each_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity other = it.entities[i];
            obb box;
            float3 normal;
            float depth;
            if (other == e || !collider_moving_box(world, other, &box) || !obb_contact(body, &box, &normal, &depth)) {
                continue;
            }
            const float3 push = float3_scale(normal, depth + 0.0001f);
            if (result->count < physics3_contacts_max) {
                result->normals[result->count] = normal;
                result->depths[result->count] = depth;
                result->dynamic |= 1 << result->count;
                result->count++;
            }
            body->centre = float3_add(body->centre, push);
            result->correction = float3_add(result->correction, push);
            if (float3_dot(normal, up) > 0.7f) {
                result->hit_ground = 1;
            }
        }
    }
}
