/*
Bodies on voxel terrain: each gathers the chunks round it as a grid of cells (fun/ground.c), colliders finds what its box
touches and physics answers (physics3_box, physics3/collisions3/fun/box.c). Here is what needs the terrain, its blocks
or bones: the ground, how far the body came, its parts, its feet on steps and the grip under it.
*/

// the head's box reaches this far past its face: the eyes (a voxel ahead, controllers3 head_camera_offset) and a
//  view's near plane
#ifndef collision_part_eyes
#define collision_part_eyes 0.12f
#endif

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// The grip of the block at a point (its BlockFriction), 1 for air or a block without one
static inline float collision_point_friction(ecs* world, const BlockLinks* blocks, collider_grid3* grid, float3 position) {
    const byte voxel = collider_grid3_value(grid, collider_grid3_cell(grid, position));
    const entity block = voxel && voxel <= blocks->length ? blocks->value[voxel - 1] : 0;
    return zox_valid(block) && zox_has(block, BlockFriction) ? zox_getv(block, BlockFriction) : 1;
}

// A body lifted onto a step (physics3_unblock: its collider a whole block up at once) rises smoothly as drawn: its
//  skeleton (its parts, and an XR view on its head) kept where it was, below the body by its lift, easing up to it
//  (collision_step_rate a second); its feet plant on the steps (bones/ik/sys/feet.c)
#define collision_step_rate 12.0f
static void collision_step_ease(ecs* world, entity e, float4 rotation, float lifted, float3 up) {
    const entity skeleton = get_skeleton(world, e);
    if (!zox_valid(skeleton) || !zox_has(skeleton, LocalPosition3D)) {
        return;
    }
    LocalPosition3D* local = zox_getm(skeleton, LocalPosition3D);
    local->value = float3_scale(local->value, expf(-collision_step_rate * (float) zox_delta_time));
    local->value = float3_sub(local->value, float4_rotate_float3(quaternion_inverse(rotation), float3_scale(up, lifted)));
}

// Feet on steps: each planted foot's ground (PlantFeet: XR's) over the body's feet (FootLift), the top of the highest
//  solid block under it up to a block over the feet, down to a block under (bones/ik/sys/feet.c stands it there)
static void collision_feet(ecs* world, const ChunkLinks* chunks, const collider_grid3* ground, entity e,
        float3 feet, byte up_axis, int up_sign) {
    const entity skeleton = get_skeleton(world, e);
    if (!zox_valid(skeleton) || !zox_has(skeleton, PlantFeet) || up_axis != 1 || up_sign != 1) {
        return;
    }
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    const float scale = ground->scale;
    for (int i = 0; i < bones->length; i++) {
        const entity thigh = bones->value[i];
        if (!zox_valid(thigh) || !zox_has(thigh, FootLift) || !zox_has(thigh, FootPlant)) {
            continue;
        }
        const float3 plant = zox_getv(thigh, FootPlant);
        const int3 at = collider_grid3_cell(ground, (float3) { plant.x, feet.y + scale * 0.01f, plant.z });
        collider_grid3 column = *ground;    // the chunks over and under it, past the body's when it's planted far off
        const int held = collider_grid3_hold(&column, (int3) { at.x, at.y - 2, at.z }, (int3) { at.x, at.y + 1, at.z }, 0);
        collider_tree3 trees[held];
        spinlock* locks[held];
        const int locked = voxel_ground_trees(world, chunks, &column, trees, locks);
        float lift = 0;
        for (int dy = 0; dy >= -2; dy--) {
            if (collider_grid3_solid(&column, (int3) { at.x, at.y + dy, at.z })) {
                const float top = (at.y + dy + 1) * scale;
                lift = dy == 0 && collider_grid3_solid(&column, (int3) { at.x, at.y + 1, at.z }) ? 0 : top - feet.y;
                break;
            }
        }
        zox_octree_locks_read_end(locks, locked);
        zox_getm(thigh, FootLift)->value = clampf(lift, -scale, scale);
    }
}

// ---------------------------------------------------------------------------
// System
// ---------------------------------------------------------------------------

// A part's box, the world: round its middle (BoneCentre, BoneSize half sizes, the body's Scale1) as its bone was last
//  placed, carried by the body's move since (from its skeleton's place then to `at`)
static obb collision_part_box(ecs* world, entity bone, float3 skeleton_at, float3 at, float scale) {
    const float4 rotation = zox_getv(bone, Rotation3D);
    const float3 offset = float3_scale(float3_sub(zox_getv(bone, BoneCentre), zox_getv(bone, BonePosition)), scale);
    const float3 centre = float3_add(zox_getv(bone, Position3D), float4_rotate_float3(rotation, offset));
    return obb_new(float3_add(centre, float3_sub(at, skeleton_at)), rotation, float3_scale(zox_getv(bone, BoneSize), scale));
}

// a limb a driver holds (IKHeld on its shoulder: XR hands on their controllers) goes where it's held, its own way; one on
//  what it holds or braces against touches it (LimbHold, bones/handling)
static byte collision_part_held(ecs* world, entity bone, entity skeleton) {
    for (int i = 0; i < 8 && zox_valid(bone) && bone != skeleton; i++, bone = zox_get_parent(world, bone)) {
        if (zox_has(bone, IKHeld)) {
            return 1;
        }
        if (zox_has(bone, LimbHold)) {
            const byte state = zox_get(bone, LimbHold)->value.state;
            return state == limb_on || state == limb_bracing;
        }
    }
    return 0;
}

// A body with a skeleton collides as its parts too (doc/design/physics.md Colliders): what sticks out of its box (a
//  head ahead of it, an arm) pushes it out sideways, its feet stand on the body's box; held limbs and worn gear (WornBone:
//  a hat's brim, a guard) don't
//      (collision_part_held)
//  - the head's box reaches forward over the eyes and their near plane (collision_part_eyes): a view never sees in
//  - a part whose middle is under the top of a step over its feet goes into stairs: a leg reaching the next one pushed the
//    body back before its box got there to be lifted onto it (tst body_stairs)
//  - returns the push, each part moved with the ones before; `normals` the ways out, `count` of them
static float3 collision_parts(ecs* world, collider_grid3* grid, entity e,
        float3 at, float reach_up, float3 up, float3* normals, int* count) {
    float3 push = float3_zero;
    *count = 0;
    const entity skeleton = get_skeleton(world, e);
    const BoneLinks* bones = zox_valid(skeleton) ? zox_get(skeleton, BoneLinks) : NULL;
    if (!bones) {
        return push;
    }
    const float scale = zox_has(e, Scale1) ? zox_getv(e, Scale1) : 1;
    const float3 skeleton_at = zox_getv(skeleton, Position3D);
    const entity head = zox_get_link(world, skeleton, HeadBoneLink);
    byte cells[256];
    for (int i = 0; i < 256; i++) {
        cells[i] = grid->cells[i] & collider_cell_step ? 0 : grid->cells[i];
    }
    collider_grid3 stepless = *grid;
    stepless.cells = cells;
    for (int i = 0; i < bones->length; i++) {
        const entity bone = bones->value[i];
        if (!zox_valid(bone) || !zox_has(bone, BoneSize) || zox_has(bone, WornBone) || collision_part_held(world, bone, skeleton)) {
            continue;
        }
        obb part = collision_part_box(world, bone, skeleton_at, float3_add(at, push), scale);
        // a held head (HeadHeld: XR's, on the view's neck) collides on the body's neck: the view's lead and reach
        //  into a wall pushed the body back off it, the view led it further (tst xr_body)
        if (bone == head && zox_has(bone, HeadHeld) && zox_has(bone, RestPosition3D)) {
            const float3 off = float3_sub(zox_getv(bone, LocalPosition3D), zox_getv(bone, RestPosition3D));
            part.centre = float3_sub(part.centre, float4_rotate_float3(zox_getv(zox_get_parent(world, bone), Rotation3D),
                float3_scale(off, scale)));
        }
        if (bone == head) {
            part.half.z += collision_part_eyes * 0.5f;
            part.centre = float3_add(part.centre, float3_scale(part.axes[2], collision_part_eyes * 0.5f));
        }
        const byte low = float3_dot(float3_sub(part.centre, at), up) + reach_up < grid->scale;
        const physics3_push result = physics3_push_out(low ? &stepless : grid, part, up);
        for (int k = 0; k < result.count; k++) {
            const float3 n = result.normals[k];
            if (fabsf(float3_dot(n, up)) > 0.7f) {
                continue;   // floors and ceilings are the body box's
            }
            // its own push, not the whole correction along it: a push out can leave it touching the same face, found
            //  again, and each counting the whole pushed it back that many times (tst terrain_hole)
            const float3 side = physics3_flatten(float3_scale(n, result.depths[k]), up);
            push = float3_add(push, side);
            if (*count < physics3_contacts_max) {
                normals[(*count)++] = n;
            }
        }
    }
    grid->missed |= stepless.missed;
    return push;
}

// the chunks a body may hold at once, their trees and locks on its worker's stack (128KB): a real body holds 1 to 8
#define collision_trees_most 4096

// the chunks round the way a body came, `margin` blocks past it: how many
//  - a way over more than collision_trees_most (hundreds of blocks a frame on every axis) stops half way, again until it fits
static int collision_hold(collider_grid3* grid, physics3_box* b, int margin) {
    const float most = collider_sweep_most * grid->scale;
    for (byte halved = 0; ; halved++) {
        const float3 from = float3_sub(b->position, b->move);
        const float3 to = float3_add(from, (float3) { clampf(b->move.x, -most, most), clampf(b->move.y, -most, most), clampf(b->move.z, -most, most) });
        const int held = collider_grid3_hold(grid, collider_grid3_cell(grid, float3_sub(float3_min(from, to), b->reach)),
            collider_grid3_cell(grid, float3_add(float3_max(from, to), b->reach)), margin);
        if (held > 0 && held <= collision_trees_most) {
            return held;
        }
        if (halved == 16) {     // not its way but its own size
            grid->size = (int3) { int_min(grid->size.x, 16), int_min(grid->size.y, 16), int_min(grid->size.z, 16) };
            return grid->size.x * grid->size.y * grid->size.z;
        }
        b->move = float3_scale(b->move, 0.5f);
        b->position = float3_sub(b->position, b->move);
    }
}

void terrain_collision_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Rotation3D);
    zox_sys_in(Bounds3D);
    zox_sys_out(Position3D);
    zox_sys_out(Velocity3D);
    zox_sys_out(Grounded);
    zox_sys_out(Omega3D);
    zox_sys_out(GroundFriction);
    zox_sys_in(ColliderHole);
    // NOTE: the same dt the physics steps used: zox_delta_time, not flecs' it->delta_time
    //  (that one isn't clamped to max_zox_delta_time on a lag spike, or overridden), and 0
    //  when the physics skipped the frame
    const float sweep_dt = zox_delta_time > zox_physics_max_delta_time ? 0 : (float) zox_delta_time;
    // a body under drag k moved v_end * g / keep this frame (physics_step: v_end = v keep, moved = v g)
    const physics_step ground_step = physics_step_new(ground_friction3, sweep_dt);
    const physics_step air_step = physics_step_new(air_friction3, sweep_dt);
    const float move_scale_ground = ground_step.keep > 0 ? ground_step.g / ground_step.keep : sweep_dt;
    const float move_scale_air = air_step.keep > 0 ? air_step.g / air_step.keep : sweep_dt;
    byte cells[256];
    collider_grid3 ground = { 0 };
    entity ground_terrain = 0;
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(Rotation3D, rotation);
        zox_sys_i(Bounds3D, bounds);
        zox_sys_o(Position3D, position);
        zox_sys_o(Velocity3D, velocity);
        zox_sys_o(Grounded, grounded);
        Omega3D* omega = Omega3D_ ? &Omega3D_[i] : NULL;
        entity terrain = zox_get_link(world, e, TerrainLink);
        if (!zox_valid(terrain)) {
            zox_logw("Terrain Invalid");
            continue;
        }
        if (!zox_has(terrain, ChunkLinks) || !zox_has(terrain, BlockScale)) {
            continue;
        }
        entity realm = zox_get_link(world, terrain, RealmLink);
        if (!zox_valid(realm) || !zox_has(realm, BlockLinks)) {
            zox_loge("Blocks Manager missing Terrain [%s]", zox_getn(terrain));
            continue;
        }
        const BlockLinks* blocks = zox_get(realm, BlockLinks);
        const float block_scale = zox_getv(terrain, BlockScale);
        if (block_scale <= 0) {
            continue;
        }
        if (terrain != ground_terrain) {
            voxel_ground_cells(world, blocks, cells);
            ground = voxel_ground(world, terrain, cells);
            ground_terrain = terrain;
        }
        const ChunkLinks* chunks = zox_get(terrain, ChunkLinks);
        const obb box = obb_new(position->value, rotation->value, bounds->value);
        physics3_box body = { .position = position->value, .velocity = velocity->value, .rotation = rotation->value,
            .omega = omega ? omega->value : float3_zero, .spins = omega != NULL, .half = bounds->value, .reach = obb_bounds(&box),
            .grounded = grounded->value, .balanced = zox_has(e, Balanced),
            .bounce = zox_has(e, Bounce) ? zox_getv(e, Bounce) : bounce_lost_force.y };
        // up against its gravity, the nearest axis (+y without any); lifts onto ledges only with gravity
        const float3 gravity = zox_has(e, Gravity3D) ? zox_getv(e, Gravity3D) : float3_zero;
        body.up_axis = physics3_up_axis(gravity, &body.up_sign);
        body.can_lift = gravity.x != 0 || gravity.y != 0 || gravity.z != 0;
        *float3_axis(&body.up, body.up_axis) = (float) body.up_sign;

        // the move this frame, worked back from the velocity, no stored state (teleports are safe)
        //  - an exact step (see physics/fun) isn't velocity * dt when drag slows it mid frame:
        //      under drag alone it moved v_end * g / keep (exact), see move_scale below
        //  - forces (gravity) leave it off by up to |a| dt^2 / 2: 5cm at 10fps, 1.4mm at 60fps
        //      the start is guessed behind the real one when the force is along the move (a fall,
        //      the sweep covers a little more) and ahead when against it (rising in a jump), well
        //      within the push-out's reach (physics3_step_scale * half a block)
        const byte dragged = zox_has(e, Frictioned) && zox_has(e, Acceleration3D);
        float move_scale = dragged ? (grounded->value ? move_scale_ground : move_scale_air) : sweep_dt;
        // by its clock, as the physics stepped it (physics_body_dt): paused, it didn't move; its drag its ground's grip
        const float ground_grip = GroundFriction_ ? GroundFriction_[i].value : 1;
        if (sweep_dt > 0 && (zox_has(e, ClockDelta) || (dragged && ground_grip != 1))) {
            const float body_dt = zox_has(e, ClockDelta) ? zox_getv(e, ClockDelta) : sweep_dt;
            const physics_step body_step = physics_step_new(physics3_drag(grounded->value, ground_grip), body_dt);
            move_scale = dragged ? (body_step.keep > 0 ? body_step.g / body_step.keep : body_dt) : body_dt;
        }
        body.move = float3_scale(velocity->value, move_scale);
        body.dt = sweep_dt > 0 && zox_has(e, ClockDelta) ? zox_getv(e, ClockDelta) : sweep_dt;

        // the chunks round it; asked for a block past those (pushed far, a long limb, walked back out of a block) it starts
        //  over with more, up to 25 blocks each way, past that is air
        physics3_box came = body;
        collider_grid3 grid = ground;
        grid.hole = ColliderHole_ ? &ColliderHole_[i].value : NULL;
        float grip = 1;
        for (int margin = 1; margin <= 25; margin *= 5) {
            const int held = collision_hold(&grid, &came, margin);
            collider_tree3 trees[held];
            spinlock* locks[held];
            const int locked = voxel_ground_trees(world, chunks, &grid, trees, locks);
            body = came;
            physics3_box_move(world, e, &grid, &body);
            // its parts out of blocks too: the body goes with them
            float3 part_normals[physics3_contacts_max];
            int part_count = 0;
            const float3 parts_push = collision_parts(world, &grid, e, body.position,
                float3_axis_value(body.reach, body.up_axis), body.up, part_normals, &part_count);
            physics3_box_push(&grid, &body, parts_push, part_normals, part_count);
            physics3_box_settle(&grid, &body);
            // its grip: the block just under its feet's middle
            if (body.hit_ground && GroundFriction_) {
                grip = collision_point_friction(world, blocks, &grid, float3_sub(body.position,
                    float3_scale(body.up, float3_axis_value(body.reach, body.up_axis) + block_scale * 0.5f * 0.5f)));
            }
            zox_octree_locks_read_end(locks, locked);
            if (!grid.missed) {
                break;
            }
        }
        position->value = body.position;
        velocity->value = body.velocity;
        rotation->value = body.rotation;
        grounded->value = body.grounded;
        if (omega) {
            omega->value = body.omega;
        }
        collision_step_ease(world, e, body.rotation, body.lifted, body.up);
        if (body.hit_ground) {
            if (GroundFriction_) {
                GroundFriction_[i].value = grip;
            }
            collision_feet(world, chunks, &ground, e, float3_sub(body.position, float3_scale(body.up,
                float3_axis_value(body.reach, body.up_axis))), body.up_axis, body.up_sign);
        }
    }
    zox_sys_on_end();
} zoxd_system(terrain_collision_system);
