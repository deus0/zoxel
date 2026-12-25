/*
Body: an oriented box (its Bounds3D turned by its Rotation3D, doc/design/physics.md Colliders), cells: aligned boxes
    |
    + separating axes (obb_contact): the way out of the least overlap, a cell skipped if that face is buried
        |
        + pushed out along it, the deepest cell first (physics3_push_out)
            |
            + each contact stops its point moving into it: slides along it, turns the body (physics3_respond)

Tunneling: it runs after the movement, so it only sees where the body ended up. When the frame's move is bigger than a
safe step, it's redone from where the body started (its velocity's way back, drag corrected), one axis at a time (y,
then x, then z), checking every layer of cells on the way. A sweep never carries it deeper into a cell it's already
in: it pushes it back out instead. Then the normal push out runs. Last line of defence: if its centre still ends up in
a solid cell, it's walked back the way it came (or straight up) until its box is clear.

Up is against the body's Gravity3D, any direction, snapped to the nearest axis (+y without one): the ground
(Grounded), the sweep's first axis, the bounce that stops a landing and the way out when stuck all follow it.

Ledges and gaps (physics3_unblock): a body moving into a cell, pushed back off it sideways, is lifted onto it instead if
its top is under physics3_step_up of the body's feet (landing on a step while pressed against a wall over it, a
house's door a block up), or a whole cell over them onto stairs (collider_cell_step), or slid sideways into a gap up to
physics3_slide away, or both, whichever is smallest and leaves the box clear. The box isn't changed: only where it's
pushed out to.
*/

// a frame's movement up to this fraction of min(half a cell, the box's least half extent) is handled by the push out
//  alone, longer moves are swept. Keep it below 1: deeper than its half width and a seam between two cells makes the
//  buried face rule (collider_grid3_deepest) skip both, which is itself a way to fall through
#ifndef physics3_step_scale
#define physics3_step_scale 0.75f
#endif

// 1 logs every box every frame (to see exactly what happens when something falls through)
#ifndef physics3_box_debug
    #define physics3_box_debug 0
#endif

// a body's box through a frame's collisions with a world of cells, apart from its components
//  - physics3_box_move, physics3_box_push for what its owner adds (its parts), physics3_box_settle
typedef struct {
    float3 position, velocity, omega;
    float4 rotation;
    float3 half;        // its box's, turned by its rotation
    float3 reach;       // the axis aligned half extents round it, as it came
    float3 move;        // how far it came this frame, worked back from its velocity
    float3 up;          // against its gravity, the nearest axis
    int up_sign;
    byte up_axis;
    byte can_lift;      // onto ledges, only with gravity
    byte spins;         // has an Omega3D
    byte balanced;      // stands up by itself (Balanced)
    byte grounded;      // ground_state_*
    float bounce;       // what a landing keeps of its speed
    float dt;           // its frame's seconds, by its clock
    byte hit_ground;    // stood on something this frame
    float lifted;       // onto a step or stairs this frame
    byte bounced[3];    // the axes its velocity bounces along
    obb box;            // where it is now
    physics3_push push; // what pushed it out
} physics3_box;

// its move's longest axis
static inline float physics3_box_longest(const float3 move) {
    float longest = float_abs(move.x);
    if (float_abs(move.y) > longest) longest = float_abs(move.y);
    if (float_abs(move.z) > longest) longest = float_abs(move.z);
    return longest;
}

// pushes a box out of what it's in where its frame's move took it, or stops it on the way there
void physics3_box_move(ecs* world, entity e, collider_grid3* grid, physics3_box* b) {
    const float half_cell = grid->scale * 0.5f;
    const float3 reach = b->reach, move = b->move, up = b->up;
    const byte up_axis = b->up_axis, can_lift = b->can_lift;
    const int up_sign = b->up_sign;
    // its box turned with it (doc/design/physics.md Colliders)
    obb box = obb_new(b->position, b->rotation, b->half);
    float min_half = reach.x;
    if (reach.y < min_half) min_half = reach.y;
    if (reach.z < min_half) min_half = reach.z;
    const float max_step = physics3_step_scale * (half_cell < min_half ? half_cell : min_half);
    float3 pos = b->position;
    const byte fast = physics3_box_longest(move) > max_step;

    // Fast: the movement system may have carried it through a wall or floor.
    // Go back to where it started and redo the move one axis at a time, stopping at
    // the first solid face. Up goes first, so a falling body lands before it slides.
    if (fast) {
        pos = float3_sub(pos, move);
        const byte sweep_order[3] = { up_axis, up_axis == 0 ? 1 : 0, up_axis == 2 ? 1 : 2 };
        for (int o = 0; o < 3; o++) {
            const byte axis = sweep_order[o];
            const float wanted = float3_axis_value(move, axis);
            if (wanted == 0) {
                continue;
            }
            float distance = wanted;
            const byte blocked = collider_grid3_sweep_axis(grid, pos, reach, axis, &distance);
            *float3_axis(&pos, axis) += distance;
            if (blocked) {
                if (axis == up_axis && wanted * (float) up_sign < 0) {
                    b->hit_ground = 1; // landed on the top face of a cell
                    b->bounced[axis] = 1; // it was moving into that face
                    continue;
                }
                // sideways into a cell: onto it or round it, the rest of the move (up to a safe step) past it
                float3 offset;
                const float rest = wanted - distance;
                float3 probe = pos;
                *float3_axis(&probe, axis) += rest > 0 ? float_min(rest, max_step) : float_max(rest, -max_step);
                if (axis != up_axis && physics3_unblock(grid, &box, probe, b->velocity, axis, up_axis, up_sign, can_lift, &offset)) {
                    pos = float3_add(probe, offset);
                    b->lifted += float_max(0, float3_dot(offset, up));
                    if (float3_axis_value(offset, up_axis) * (float) up_sign > 0) {
                        b->hit_ground = 1;
                    }
                    continue;
                }
                b->bounced[axis] = 1; // it was moving into that face
            }
        }
    }
#if physics3_box_debug
    const float3 swept = pos;
#endif

    // push out of anything it's still in (at normal speed this is the only step)
    box.centre = pos;
    b->push = physics3_push_out(grid, box, up);
    float3 c = b->push.correction;
    // pushed back sideways off a cell it's moving into: onto it or round it instead, if that's clear
    for (byte axis = 0; axis < 3; axis++) {
        float3 offset;
        if (axis != up_axis && float3_axis_value(c, axis) * float3_axis_value(b->velocity, axis) < 0 &&
                physics3_unblock(grid, &box, pos, b->velocity, axis, up_axis, up_sign, can_lift, &offset)) {
            c = offset;
            b->lifted += float_max(0, float3_dot(offset, up));
            b->push.count = 0;   // onto it or round it, not stopped by it
            if (float3_axis_value(offset, up_axis) * (float) up_sign > 0) {
                b->hit_ground = 1;
            }
            break;
        }
    }
    // squeezed from both sides: turned to fit there, if a turn does (a turned body in a door)
    float4 turned;
    if (b->spins && physics3_squeezed(&b->push, up) &&
            physics3_turn_fit(grid, float3_add(pos, float3_sub(c, physics3_flatten(c, up))),
                b->rotation, b->half, up, physics3_squeeze_rate * b->dt, &turned)) {
        b->rotation = turned;
        b->omega = physics3_flatten(b->omega, float4_rotate_float3(quaternion_inverse(turned), up));
        box = obb_new(pos, turned, b->half);
        b->push = physics3_push_out(grid, box, up);
        c = b->push.correction;
    }
    pos = float3_add(pos, c);
    if (b->push.hit_ground) {
        b->hit_ground = 1;
    }
    // lifted onto a ledge: its velocity into the ledge's side bounces, as a wall would
    if (!b->push.count) {
        if (c.x * b->velocity.x < 0) b->bounced[0] = 1;
        if (c.y * b->velocity.y < 0) b->bounced[1] = 1;
        if (c.z * b->velocity.z < 0) b->bounced[2] = 1;
    }
    box.centre = pos;
    physics3_push_moving(world, e, &box, up, &b->push);
    if (b->push.hit_ground) {
        b->hit_ground = 1;
    }
#if physics3_box_debug
    zox_logw("box [%llu] dt %.4f vel %.3f %.3f %.3f | end %.3f %.3f %.3f | fast %i swept %.3f %.3f %.3f | pushed out %.3f %.3f %.3f | ground %i",
        (unsigned long long) e, zox_delta_time,
        b->velocity.x, b->velocity.y, b->velocity.z,
        b->position.x, b->position.y, b->position.z,
        fast, swept.x, swept.y, swept.z,
        box.centre.x, box.centre.y, box.centre.z,
        b->hit_ground);
#endif
    b->box = box;
    b->position = box.centre;
}

// a push from outside its box (its parts, out of cells it isn't in), taken if there's room for it there, and it isn't
//  moving into what pushed it after
void physics3_box_push(collider_grid3* grid, physics3_box* b, float3 push, const float3* normals, int count) {
    const float3 position = float3_add(b->position, push);
    if (collider_grid3_overlaps(grid, b->box, position, collider_cell_solid)) {
        return;
    }
    b->position = position;
    for (int i = 0; i < count; i++) {
        physics3_clip_into(&b->velocity, normals[i]);
    }
}

// the end of its frame: never left with its middle in a solid cell, its ground state, and its answer to what it hit
void physics3_box_settle(collider_grid3* grid, physics3_box* b) {
    const float3 move = b->move, up = b->up;
    const byte up_axis = b->up_axis;
    // The last line of defence: its centre must never be inside a solid cell.
    // If it is, it got in some other way (a teleport, a spawn inside terrain, or a movement
    // system that moved it further than velocity * dt). Walk it back the way it came,
    // a quarter cell at a time, until its box is clear. If that fails, try straight up.
    if (collider_grid3_solid_at(grid, b->position)) {
        const float move_max = physics3_box_longest(move);
        const float step_length = grid->scale * 0.25f;
        const float3 stuck = b->position;
        float3 pos = stuck;
        byte freed = 0;
        for (int attempt = 0; attempt < 2 && !freed; attempt++) {
            float3 back = float3_zero; // straight up
            *float3_axis(&back, up_axis) = (float) b->up_sign * step_length;
            if (attempt == 0) {
                if (move_max <= 0) {
                    continue;
                }
                const float scale = step_length / move_max;
                back.x = -move.x * scale;
                back.y = -move.y * scale;
                back.z = -move.z * scale;
            }
            pos = stuck;
            for (int n = 0; n < 64; n++) {
                pos = float3_add(pos, back);
                if (!collider_grid3_overlaps(grid, b->box, pos, collider_cell_solid)) {
                    freed = 1;
                    break;
                }
            }
        }
        if (freed) {
            const float3 fix = float3_sub(pos, stuck);
            if (fix.x * b->velocity.x < 0) b->bounced[0] = 1;
            if (fix.y * b->velocity.y < 0) b->bounced[1] = 1;
            if (fix.z * b->velocity.z < 0) b->bounced[2] = 1;
            b->position = pos;
        }
    }

    // ground state: grounded -> leaving -> air
    if (b->hit_ground) {
        b->grounded = ground_state_grounded;
    } else if (b->grounded == ground_state_grounded) {
        b->grounded = ground_state_leaving;
    } else if (b->grounded == ground_state_leaving) {
        b->grounded = ground_state_air;
    }

    // what a bounce keeps: along up its landing's (bounce_lost_force.y 0, landings don't bounce, a body's Bounce if
    //  it has one), .x along the others
    const float landing = fabsf(float3_dot(b->velocity, up)) > physics3_bounce_min ? b->bounce : bounce_lost_force.y;
    for (byte axis = 0; axis < 3; axis++) {
        if (b->bounced[axis]) {
            *float3_axis(&b->velocity, axis) *= -(axis == up_axis ? landing :
                (up_axis == 1 ? float3_axis_value(bounce_lost_force, axis) : bounce_lost_force.x));
        }
    }
    // each contact stops its point moving into it, sliding along it, and turns the body (physics3_respond)
    b->box.centre = b->position;
    const float grip = b->balanced ? physics3_feet_grip : 1;
    physics3_respond(grid, &b->push, &b->box, b->rotation, up, grip, landing,
        &b->velocity, b->spins ? &b->omega : NULL);
}
