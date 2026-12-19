/*
Body: an oriented box (its Bounds3D turned by its Rotation3D, doc/design/physics.md Colliders), blocks: aligned boxes
    |
    + separating axes (obb_contact): the way out of the least overlap, a block skipped if that face is buried
        |
        + pushed out along it, the deepest block first (collision_resolve)
            |
            + each contact stops its point moving into it: slides along it, turns the body (collision_respond)

Tunneling: this system runs AFTER the movement system, so it only sees where the entity
ended up. When the frame's movement is bigger than a safe step, the move is redone from
where the entity started (position - velocity * dt, drag corrected), one axis at a time (y, then x, then z),
checking every voxel layer on the way. A sweep never carries the entity deeper into a block
it is already standing in: it pushes it back out instead. Then the normal push-out runs.
Last line of defence: if the entity's centre still ends up inside a solid block, it is
walked back the way it came (or straight up) until its box is clear.

Up is against the body's Gravity3D, any direction, snapped to the nearest axis (+y without one): the ground
(Grounded), the sweep's first axis, the bounce that stops a landing and the way out when stuck all follow it.

Ledges and gaps (collision_unblock): a body moving into a block, pushed back off it sideways, is lifted onto it
instead if its top is under collision_step_up of the body's feet (landing on a step while pressed against a wall
over it, a house's door a block up), or a whole block over them onto stairs (zox_block_stairs), or slid sideways into a gap up to collision_slide away, or both, whichever is
smallest and leaves the box clear. The box isn't changed: only where it's pushed out to.
*/

// A frame's movement up to this fraction of min(half block, smallest entity half extent)
// is handled by the push-out alone; bigger moves are swept. Keep it below 1: deeper than
// the entity half width and a seam between two voxels makes the "buried face" rule
// discard BOTH voxels, which is itself a way to fall through.
#ifndef collision_step_scale
#define collision_step_scale 0.75f
#endif

// a body pushed back off a block is lifted onto it instead when its top is this many blocks (or less) over its feet
#ifndef collision_step_up
#define collision_step_up 0.5f
#endif
// or slid sideways this many blocks (or less) into a gap beside it
#ifndef collision_slide
#define collision_slide 0.25f
#endif
// corners this many blocks (or less) off touching count as touching (collision_respond): a body lying near flat rests
//  on its face, not rocking from corner to corner
#ifndef collision_patch
#define collision_patch 0.05f
#endif
// a Balanced body standing on the ground turns this freely about its up from a contact: its feet's friction holds
//  most of a graze's turn (pressed into a wall it settles there, not spinning and grinding), a hard knock still turns
//  it and its steering turns it back
// the head's box reaches this far past its face: the eyes (a voxel ahead, controllers3 head_camera_offset) and a
//  view's near plane
#ifndef collision_part_eyes
#define collision_part_eyes 0.12f
#endif
#ifndef collision_grip
#define collision_grip 0.1f
#endif

// Set to 1 to log every entity every frame (to see exactly what happens when something falls through).
#ifndef collision_debug
    #define collision_debug 0
#endif

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// A voxel's collider: voxel 0 and an invalid block are air, a block without a BlockCollider is solid.
static inline byte collision_voxel_collider(ecs* world, const BlockLinks* blocks, byte voxel) {
    if (!voxel) {
        return zox_block_air;
    }
    entity block = blocks->value[voxel - 1];
    if (!zox_valid(block)) {
        return zox_block_air;
    }
    if (!zox_has(block, BlockCollider)) {
        return zox_block_solid;
    }
    return zox_getv(block, BlockCollider);
}

// Remembers the last chunk we looked at. Neighbouring voxels almost always share
// a chunk, so this skips the hashmap lookup and the component fetches.
typedef struct {
    byte loaded; // cache holds a lookup for `position`
    byte found;  // a chunk with voxels exists at `position`
    byte depth;
    int3 position;
    entity chunk;
    const VoxelNode* octree;
    const ActiveOctree* actives;    // what's switched on in it, NULL if nothing is (most chunks)
} collision_chunk_cache;

// Returns 1 if there is a chunk with voxels at chunk_position (and fills the cache), else 0.
static inline byte collision_chunk_select(ecs* world, collision_chunk_cache* cache,
        const ChunkLinks* chunks, int3 chunk_position) {
    if (cache->loaded && int3_equals(cache->position, chunk_position)) {
        return cache->found;
    }
    cache->loaded = 1;
    cache->position = chunk_position;
    cache->chunk = int3_hashmap_get(chunks->value, chunk_position);
    entity chunk = cache->chunk;
    cache->found = zox_valid(chunk) && zox_has(chunk, VoxelNode);
    if (cache->found) {
        cache->octree = zox_get(chunk, VoxelNode);
        cache->depth = zox_getv(chunk, NodeDepth);
        cache->actives = zox_has(chunk, ActiveOctree) ? zox_get(chunk, ActiveOctree) : NULL;
        if (!active_octree_any(cache->actives)) {
            cache->actives = NULL;
        }
    }
    return cache->found;
}

// Everything the collision functions need to know about the terrain an entity is on.
typedef struct {
    ecs* world;
    const BlockLinks* blocks;
    const ChunkLinks* chunks;
    byte depth;        // terrain NodeDepth
    float block_scale; // terrain BlockScale
} collision_terrain;

#define collision_contacts_max 4

// a push-out: how far, whether it stood on something, and each contact's way out, how deep, and the body's point in
//  it, deepest first (for the velocity's and the spin's response, collision_respond)
typedef struct {
    float3 correction;
    byte hit_ground;
    byte count;
    float3 normals[collision_contacts_max];
    float depths[collision_contacts_max];
    byte dynamic;   // a bit per contact: against a moving body's box, not the terrain's blocks
} collision_result;

static inline float collision_axis_get(float3 v, byte axis) {
    return axis == 0 ? v.x : (axis == 1 ? v.y : v.z);
}

static inline float* collision_axis_ptr(float3* v, byte axis) {
    return axis == 0 ? &v->x : (axis == 1 ? &v->y : &v->z);
}

static inline int collision_axis_get_int(int3 v, byte axis) {
    return axis == 0 ? v.x : (axis == 1 ? v.y : v.z);
}

static inline int* collision_axis_int(int3* v, byte axis) {
    return axis == 0 ? &v->x : (axis == 1 ? &v->y : &v->z);
}

// Smallest overlap axis, same tie order everywhere: x, then y, then z.
static inline byte collision_smallest_axis(float3 overlap) {
    if (overlap.x <= overlap.y && overlap.x <= overlap.z) {
        return 0;
    }
    if (overlap.y <= overlap.z) {
        return 1;
    }
    return 2;
}

// World position of block (0,0,0)'s lower corner. Block k on an axis spans
// [origin + k * scale, origin + (k + 1) * scale).
static inline float3 collision_block_origin(float block_scale) {
    const int3 zero = { 0, 0, 0 };
    return block_position_to_real_position(zero, block_scale);
}

// Which block a coordinate is in. Rounds DOWN, so negative coordinates land in the right
// block (a plain (int) cast puts -0.3 in block 0 instead of -1 and misses the ground below 0).
static inline int collision_block_index(float value, float origin, float block_scale) {
    const float f = (value - origin) / block_scale;
    int i = (int) f;
    if ((float) i > f) {
        i--;
    }
    return i;
}

static inline int3 collision_block_position(float3 position, float3 origin, float block_scale) {
    int3 block_position;
    block_position.x = collision_block_index(position.x, origin.x, block_scale);
    block_position.y = collision_block_index(position.y, origin.y, block_scale);
    block_position.z = collision_block_index(position.z, origin.z, block_scale);
    return block_position;
}

// The voxel at this block position, and where it is in its chunk. Missing chunks count as air (0).
static inline byte collision_block_voxel(const collision_terrain* terrain, collision_chunk_cache* cache,
        int3 block_position, byte3* local_position) {
    const int3 chunk_position = block_position_to_chunk_position(block_position, terrain->depth);
    if (!collision_chunk_select(terrain->world, cache, terrain->chunks, chunk_position)) {
        return 0;
    }
    *local_position = block_position_to_local_position(block_position, terrain->depth, cache->depth);
    return getv_VoxelNode(cache->octree, cache->depth, *local_position);
}

// The collider of the voxel at this block position, and where it is in its chunk. Missing chunks count as open air.
static inline byte collision_block_collider(const collision_terrain* terrain, collision_chunk_cache* cache,
        int3 block_position, byte3* local_position) {
    return collision_voxel_collider(terrain->world, terrain->blocks, collision_block_voxel(terrain, cache, block_position, local_position));
}

// The grip of the block at a point (its BlockFriction), 1 for air or a block without one
static inline float collision_point_friction(const collision_terrain* terrain, collision_chunk_cache* cache, float3 position) {
    ecs* world = terrain->world;
    byte3 local_position;
    const byte voxel = collision_block_voxel(terrain, cache,
        collision_block_position(position, collision_block_origin(terrain->block_scale), terrain->block_scale), &local_position);
    const entity block = voxel && voxel <= terrain->blocks->length ? terrain->blocks->value[voxel - 1] : 0;
    return zox_valid(block) && zox_has(block, BlockFriction) ? zox_getv(block, BlockFriction) : 1;
}

// Is there a solid voxel at this block position?
// Used for every solidity check (hit voxels AND their neighbours), so they can't disagree.
static inline byte collision_block_solid(const collision_terrain* terrain, collision_chunk_cache* cache,
        int3 block_position) {
    byte3 local_position;
    const byte collider = collision_block_collider(terrain, cache, block_position, &local_position);
    if (collider == zox_block_air) {
        return 0;
    }
    // an open door's part (zox_block_open, switched on in its ActiveOctree) is walked through
    return collider != zox_block_open || !cache->actives || !getv_ActiveOctree(cache->actives, cache->depth, local_position);
}

// Is the block containing this point solid?
static inline byte collision_point_solid(const collision_terrain* terrain, collision_chunk_cache* cache,
        float3 position) {
    const float3 origin = collision_block_origin(terrain->block_scale);
    return collision_block_solid(terrain, cache, collision_block_position(position, origin, terrain->block_scale));
}

// A block's box
static inline obb collision_block_obb(int3 block_position, float block_scale) {
    const float half_block = block_scale * 0.5f;
    return obb_aligned(float3_add(block_position_to_real_position(block_position, block_scale), float3_single(half_block)),
        float3_single(half_block));
}

// The integer range of blocks round a body's box (its axis aligned reach), `shrink` in from it on each side
static inline void collision_block_range(const obb* body, float block_scale, float shrink, int3* block_min, int3* block_max) {
    const float3 origin = collision_block_origin(block_scale);
    const float3 reach = float3_subtract(obb_bounds(body), float3_single(shrink));
    *block_min = collision_block_position(float3_subtract(body->centre, reach), origin, block_scale);
    *block_max = collision_block_position(float3_add(body->centre, reach), origin, block_scale);
}

// Does a body's box, moved to `position`, overlap any solid block (stairs: any stairs)? Faces it only touches don't count.
static byte collision_box_overlaps(const collision_terrain* terrain, collision_chunk_cache* cache,
        obb body, float3 position, byte stairs) {
    const float skin = terrain->block_scale * 0.001f;
    body.centre = position;
    int3 block_min, block_max, block_position;
    collision_block_range(&body, terrain->block_scale, skin, &block_min, &block_max);
    for (block_position.x = block_min.x; block_position.x <= block_max.x; block_position.x++) {
        for (block_position.y = block_min.y; block_position.y <= block_max.y; block_position.y++) {
            for (block_position.z = block_min.z; block_position.z <= block_max.z; block_position.z++) {
                byte3 local;
                if (stairs ? collision_block_collider(terrain, cache, block_position, &local) != zox_block_stairs :
                        !collision_block_solid(terrain, cache, block_position)) {
                    continue;
                }
                const obb block = collision_block_obb(block_position, terrain->block_scale);
                float3 normal;
                float depth;
                if (obb_contact(&body, &block, &normal, &depth) && depth > skin) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

static inline byte collision_box_blocked(const collision_terrain* terrain, collision_chunk_cache* cache,
        obb body, float3 position) {
    return collision_box_overlaps(terrain, cache, body, position, 0);
}

// ---------------------------------------------------------------------------
// Push-out
// ---------------------------------------------------------------------------

// The main world axis of a direction
static inline byte collision_main_axis(float3 n) {
    return collision_smallest_axis((float3) { -fabsf(n.x), -fabsf(n.y), -fabsf(n.z) });
}

// The body's deepest contact with a solid block (separating axes, obb_contact), its way out and depth
//  - a buried face (the neighbouring block across the way out's main axis is solid: an internal seam or an edge
//    graze) belongs to that neighbour, the block is skipped, never pushed out another way (that axis' overlap is
//    usually a whole block, which launches the body on top of it)
static byte collision_deepest(const collision_terrain* terrain, collision_chunk_cache* cache, const obb* body,
        float3* normal, float* depth) {
    byte found = 0;
    *depth = 0;
    int3 block_min, block_max, block_position;
    collision_block_range(body, terrain->block_scale, 0, &block_min, &block_max);
    for (block_position.x = block_min.x; block_position.x <= block_max.x; block_position.x++) {
        for (block_position.y = block_min.y; block_position.y <= block_max.y; block_position.y++) {
            for (block_position.z = block_min.z; block_position.z <= block_max.z; block_position.z++) {
                if (!collision_block_solid(terrain, cache, block_position)) {
                    continue;
                }
                const obb block = collision_block_obb(block_position, terrain->block_scale);
                float3 n;
                float d;
                if (!obb_contact(body, &block, &n, &d) || d <= *depth) {
                    continue;   // touching, not intersecting, or shallower
                }
                const byte axis = collision_main_axis(n);
                int3 neighbor = block_position;
                *collision_axis_int(&neighbor, axis) += collision_axis_get(n, axis) > 0 ? 1 : -1;
                if (collision_block_solid(terrain, cache, neighbor)) {
                    continue;
                }
                found = 1;
                *normal = n;
                *depth = d;
            }
        }
    }
    return found;
}

// Pushes a body's box out of the solid blocks it overlaps, the deepest contact first, along each contact's way out
//  (a turned body by its own sides, not the axis aligned box round it). Returns the push, it moves nothing itself.
static collision_result collision_resolve(const collision_terrain* terrain, collision_chunk_cache* cache,
        obb body, float3 up) {
    collision_result result = { 0 };
    float3 normal;
    float depth;
    while (result.count < collision_contacts_max && collision_deepest(terrain, cache, &body, &normal, &depth)) {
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

// ---------------------------------------------------------------------------
// Sweep (fast movement)
// ---------------------------------------------------------------------------

// Moves a box centred at `position` along one axis by *distance, checking every voxel
// layer on the way, nearest first. Returns 1 and shortens *distance when something blocks:
// - a solid voxel ahead: stop at its face
// - a solid voxel the box is already in, on the side it's moving towards (judged the same
//   way as collision_resolve): get pushed back out of it, never carried deeper.
static byte collision_sweep_axis(const collision_terrain* terrain, collision_chunk_cache* cache,
        float3 position, float3 half_extents, byte axis, float* distance) {
    const float block_scale = terrain->block_scale;
    const float half_block = block_scale * 0.5f;
    float d = *distance;
    if (d == 0 || block_scale <= 0) {
        return 0;
    }
    const float skin = block_scale * 0.001f;
    // Absurdly long moves are cut short: the entity stops early instead of skipping anything.
    const float max_distance = 256.0f * block_scale;
    if (d > max_distance) d = max_distance;
    if (d < -max_distance) d = -max_distance;
    *distance = d;
    const int direction = d > 0 ? 1 : -1;
    const float3 origin = collision_block_origin(block_scale);
    const float3 to_center = float3_single(half_block);

    float3 lower = float3_subtract(position, half_extents);
    float3 upper = float3_add(position, half_extents);
    // Shrink the box a little on the other axes, so a face we are only resting on or
    // sliding along (the floor under us while moving sideways) doesn't block the move.
    if (axis != 0) { lower.x += skin; upper.x -= skin; }
    if (axis != 1) { lower.y += skin; upper.y -= skin; }
    if (axis != 2) { lower.z += skin; upper.z -= skin; }
    // The face that leads the move, then stretch the box along the axis to cover the whole path.
    const float leading = d > 0 ? collision_axis_get(upper, axis) : collision_axis_get(lower, axis);
    if (d > 0) {
        *collision_axis_ptr(&upper, axis) += d;
    } else {
        *collision_axis_ptr(&lower, axis) += d;
    }

    const int3 block_min = collision_block_position(lower, origin, block_scale);
    const int3 block_max = collision_block_position(upper, origin, block_scale);
    const byte axis_a = axis == 0 ? 1 : 0;
    const byte axis_b = axis == 2 ? 1 : 2;
    const int a_min = collision_axis_get_int(block_min, axis_a);
    const int a_max = collision_axis_get_int(block_max, axis_a);
    const int b_min = collision_axis_get_int(block_min, axis_b);
    const int b_max = collision_axis_get_int(block_max, axis_b);
    // Start at the trailing side: layers the box is already in come first, then layers ahead.
    const int first = d > 0 ? collision_axis_get_int(block_min, axis) : collision_axis_get_int(block_max, axis);
    const int last = d > 0 ? collision_axis_get_int(block_max, axis) : collision_axis_get_int(block_min, axis);

    int3 block_position = block_min;
    for (int layer = first; ; layer += direction) {
        *collision_axis_int(&block_position, axis) = layer;
        // The face of this layer we would run into
        const float layer_lower = collision_axis_get(origin, axis) + (float) layer * block_scale;
        const float face = d > 0 ? layer_lower : layer_lower + block_scale;
        const byte ahead = d > 0 ? (face >= leading - skin) : (face <= leading + skin);
        byte hit = 0;
        for (int a = a_min; a <= a_max && !hit; a++) {
            *collision_axis_int(&block_position, axis_a) = a;
            for (int b = b_min; b <= b_max; b++) {
                *collision_axis_int(&block_position, axis_b) = b;
                if (!collision_block_solid(terrain, cache, block_position)) {
                    continue;
                }
                if (ahead) {
                    hit = 1;
                    break;
                }
                // The box is already inside this layer. Like collision_resolve, it only counts
                // if this axis is the smallest overlap, the block is on the side we're moving
                // towards, and the face we'd be pushed out through isn't buried.
                const float3 block_center = float3_add(block_position_to_real_position(block_position, block_scale), to_center);
                const float3 delta = float3_subtract(position, block_center);
                const float3 overlap = {
                    (half_extents.x + half_block) - float_abs(delta.x),
                    (half_extents.y + half_block) - float_abs(delta.y),
                    (half_extents.z + half_block) - float_abs(delta.z)
                };
                if (overlap.x <= 0 || overlap.y <= 0 || overlap.z <= 0) {
                    continue;
                }
                if (collision_smallest_axis(overlap) != axis) {
                    continue; // side contact, collision_resolve deals with it
                }
                const float delta_axis = collision_axis_get(delta, axis);
                if (d > 0 ? delta_axis >= 0 : delta_axis <= 0) {
                    continue; // block is behind the centre, we're moving away from it
                }
                int3 neighbor = block_position;
                *collision_axis_int(&neighbor, axis) -= direction;
                if (collision_block_solid(terrain, cache, neighbor)) {
                    continue; // buried face
                }
                hit = 1;
                break;
            }
        }
        if (hit) {
            // Ahead: stop at its face. Already inside: pushed back out to its face.
            float allowed = face - leading;
            if (d > 0 ? allowed > d : allowed < d) {
                allowed = d;
            }
            *distance = allowed;
            return 1;
        }
        if (layer == last) {
            break;
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// Ledges and gaps
// ---------------------------------------------------------------------------

// A box at `position` is in a block it moved into along `axis`. Finds the smallest way out that isn't back:
// a lift along up onto the block (its feet to the next block boundary over them, up to collision_step_up), a slide
// along another axis into a gap (an edge to the next boundary, up to collision_slide), or a lift and a slide.
// Returns 1 and the offset when the box there is clear.
static byte collision_unblock(const collision_terrain* terrain, collision_chunk_cache* cache,
        const obb* body, float3 position, float3 velocity, byte axis, byte up_axis, int up_sign, byte can_lift, float3* offset) {
    if (!collision_box_blocked(terrain, cache, *body, position)) {
        return 0;   // not in anything
    }
    const float3 half_extents = obb_bounds(body);
    const float scale = terrain->block_scale;
    const float skin = scale * 0.001f;
    float3 lifts[3] = { float3_zero, float3_zero, float3_zero };
    int lift_count = 1;
    if (can_lift) {
        const float feet = (float) up_sign * collision_axis_get(position, up_axis) - collision_axis_get(half_extents, up_axis);
        const float lift = ceilf(feet / scale) * scale - feet;
        if (lift > skin && lift <= collision_step_up * scale) {
            *collision_axis_ptr(&lifts[lift_count++], up_axis) = (float) up_sign * lift;
        }
        // a block more onto stairs
        if (lift <= collision_step_up * scale && collision_box_overlaps(terrain, cache, *body, position, 1)) {
            *collision_axis_ptr(&lifts[lift_count++], up_axis) = (float) up_sign * (lift + scale);
        }
    }
    float3 slides[5] = { float3_zero };
    int slide_count = 1;
    for (byte b = 0; b < 3; b++) {
        if (b == axis || b == up_axis) {
            continue;
        }
        const float lower = collision_axis_get(position, b) - collision_axis_get(half_extents, b);
        const float upper = collision_axis_get(position, b) + collision_axis_get(half_extents, b);
        const float shifts[2] = { ceilf(lower / scale) * scale - lower, floorf(upper / scale) * scale - upper };
        for (int k = 0; k < 2; k++) {
            // never against its way sideways (a body held under a view slid back and forth by a jagged wall)
            if (float_abs(shifts[k]) > skin && float_abs(shifts[k]) <= collision_slide * scale &&
                    shifts[k] * collision_axis_get(velocity, b) >= 0) {
                slides[slide_count] = float3_zero;
                *collision_axis_ptr(&slides[slide_count], b) = shifts[k];
                slide_count++;
            }
        }
    }
    byte found = 0;
    float best = 0;
    for (int l = 0; l < lift_count; l++) {
        for (int k = 0; k < slide_count; k++) {
            if (!l && !k) {
                continue;
            }
            const float3 move = float3_add(lifts[l], slides[k]);
            const float length = float3_length(move);
            if (found && length >= best) {
                continue;
            }
            if (!collision_box_blocked(terrain, cache, *body, float3_add(position, move))) {
                found = 1;
                best = length;
                *offset = move;
            }
        }
    }
    return found;
}

// pressed from two sides (a door frame's two edges): two sideways contacts over 60 degrees apart, facing each other
//  (its sides on the edges) or its corner wedged between them (its two front faces, at right angles; met one edge
//  first in short frames, that contact's spin turns it there: tst doorway_wedged)
static inline byte collision_squeezed(const collision_result* result, float3 up) {
    for (int i = 0; i < result->count; i++) {
        for (int j = i + 1; j < result->count; j++) {
            if (fabsf(float3_dot(result->normals[i], up)) < 0.7f && fabsf(float3_dot(result->normals[j], up)) < 0.7f &&
                    float3_dot(result->normals[i], result->normals[j]) < 0.5f) {
                return 1;
            }
        }
    }
    return 0;
}

// A body squeezed in a gap it's turned too wide for (a door frame): the least turn about its up, either way up to
//  collision_turn_max, that fits it there (on the floor: its push up kept) (doc/design/physics.md: it squeezes through); its facing turns it back after
#define collision_turn_step 0.0873f     // 5 degrees
#define collision_turn_max 9            // steps, 45 degrees
static byte collision_turn_fit(const collision_terrain* terrain, collision_chunk_cache* cache, float3 position,
        float4 rotation, float3 half, float3 up, float4* turned) {
    for (int k = 1; k <= collision_turn_max; k++) {
        for (int sign = -1; sign <= 1; sign += 2) {
            const float4 turn = quaternion_rotate(quaternion_from_axis_angle(up, sign * k * collision_turn_step), rotation);
            if (!collision_box_blocked(terrain, cache, obb_new(position, turn, half), position)) {
                *turned = turn;
                return 1;
            }
        }
    }
    return 0;
}

// A body lifted onto a step (collision_unblock: its collider a whole block up at once) rises smoothly as drawn: its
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
static void collision_feet(ecs* world, const collision_terrain* terrain, collision_chunk_cache* cache, entity e,
        float3 feet, byte up_axis, int up_sign) {
    const entity skeleton = get_skeleton(world, e);
    if (!zox_valid(skeleton) || !zox_has(skeleton, PlantFeet) || up_axis != 1 || up_sign != 1) {
        return;
    }
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    const float scale = terrain->block_scale;
    const float3 origin = collision_block_origin(scale);
    for (int i = 0; i < bones->length; i++) {
        const entity thigh = bones->value[i];
        if (!zox_valid(thigh) || !zox_has(thigh, FootLift) || !zox_has(thigh, FootPlant)) {
            continue;
        }
        const float3 plant = zox_getv(thigh, FootPlant);
        const int3 at = collision_block_position((float3) { plant.x, feet.y + scale * 0.01f, plant.z }, origin, scale);
        float lift = 0;
        for (int dy = 0; dy >= -2; dy--) {
            if (collision_block_solid(terrain, cache, (int3) { at.x, at.y + dy, at.z })) {
                const float top = origin.y + (at.y + dy + 1) * scale;
                lift = dy == 0 && collision_block_solid(terrain, cache, (int3) { at.x, at.y + 1, at.z }) ? 0 : top - feet.y;
                break;
            }
        }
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

// a limb a driver holds (IKHeld on its shoulder: XR hands on their controllers) goes where it's held, its own way
static byte collision_part_held(ecs* world, entity bone, entity skeleton) {
    for (int i = 0; i < 8 && zox_valid(bone) && bone != skeleton; i++, bone = zox_get_parent(world, bone)) {
        if (zox_has(bone, IKHeld)) {
            return 1;
        }
    }
    return 0;
}

// A body with a skeleton collides as its parts too (doc/design/physics.md Colliders): what sticks out of its box (a
//  head ahead of it, an arm) pushes it out sideways, its feet stand on the body's box; held limbs and worn gear (WornBone:
//  a hat's brim, a guard) don't
//      (collision_part_held)
//  - the head's box reaches forward over the eyes and their near plane (collision_part_eyes): a view never sees in
//  - returns the push, each part moved with the ones before; `normals` the ways out, `count` of them
static float3 collision_parts(ecs* world, const collision_terrain* terrain, collision_chunk_cache* cache, entity e,
        float3 at, float3 up, float3* normals, int* count) {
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
        const collision_result result = collision_resolve(terrain, cache, part, up);
        for (int k = 0; k < result.count; k++) {
            const float3 n = result.normals[k];
            if (fabsf(float3_dot(n, up)) > 0.7f) {
                continue;   // floors and ceilings are the body box's
            }
            // its own push, not the whole correction along it: a push out can leave it touching the same face, found
            //  again, and each counting the whole pushed it back that many times (tst terrain_hole)
            const float3 side = physics3_flatten(float3_scale(n, result.depths[k]), up);
            push = float3_add(push, side);
            if (*count < collision_contacts_max) {
                normals[(*count)++] = n;
            }
        }
    }
    return push;
}

// Moving solid bodies (a swung door): the body's box against theirs (round its ColliderOffset), turned as they are now,
//  pushed out along the way out (obb_contact), each contact added to the result for the response
static void collision_dynamic_bodies(ecs* world, entity e, obb* body, const float3 up, collision_result* result) {
    ecs_iter_t it = ecs_each_id(world, zox_id(DynamicCollider));
    while (ecs_each_next(&it)) {
        for (int i = 0; i < it.count; i++) {
            const entity other = it.entities[i];
            if (other == e || zox_is_prefab(other) || zox_has(other, Disabled) ||
                (zox_has(other, CollisionDisabled) && zox_getv(other, CollisionDisabled)) ||
                !zox_has(other, Position3D) || !zox_has(other, Bounds3D) || !zox_has(other, Rotation3D)) {
                continue;
            }
            const float4 turn = zox_getv(other, Rotation3D);
            const float3 off = zox_has(other, ColliderOffset) ? float4_rotate_float3(turn, zox_getv(other, ColliderOffset)) : float3_zero;
            const obb box = obb_new(float3_add(zox_getv(other, Position3D), off), turn, zox_getv(other, Bounds3D));
            float3 normal;
            float depth;
            if (!obb_contact(body, &box, &normal, &depth)) {
                continue;
            }
            const float3 push = float3_scale(normal, depth + 0.0001f);
            if (result->count < collision_contacts_max) {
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

// a box's turn for a push at a body point (its frame): inverse inertia (a solid box, per unit mass) times the push
static inline float3 collision_spin_for(const float3 half, const float3 r, const float3 push) {
    const float3 torque = float3_cross(r, push);
    return (float3) { torque.x * 3 / (half.y * half.y + half.z * half.z + 1e-6f),
        torque.y * 3 / (half.x * half.x + half.z * half.z + 1e-6f),
        torque.z * 3 / (half.x * half.x + half.y * half.y + 1e-6f) };
}

// a point of a body (its frame, from its centre) moving into a surface along `normal` (world): under 0 it is
static inline float collision_into(const float4 rotation, const float3 r, const float3 n, const float3 velocity,
        const float3* omega) {
    const float3 spin = omega ? *omega : float3_zero;
    return float3_dot(float3_add(physics3_world_to_body(rotation, velocity), float3_cross(spin, r)), n);
}

// One contact's touching points (collision_touching) stop moving into it, together: rigid body impulses per unit mass,
//  each point's summed over passes and never pulling (projected Gauss Seidel), bouncing back by `bounce`, sliding along
//  it otherwise; off the centre they turn the body (its Omega3D, in its frame, none without one)
//  - `grip`: how freely it turns about its own up (1 free): a standing body's feet grip the ground (collision_grip)
static void collision_impulses(const float4 rotation, const float3 half, const float3* points, const int count,
        const float3 normal, const float bounce, const float grip, float3* velocity, float3* omega) {
    const float3 n = physics3_world_to_body(rotation, normal);
    float pushed[8] = { 0 }, wanted[8];
    for (int k = 0; k < count; k++) {
        const float into = collision_into(rotation, points[k], n, *velocity, omega);
        wanted[k] = into < 0 ? -bounce * into : 0;
    }
    for (int pass = 0; pass < 4; pass++) {
        for (int k = 0; k < count; k++) {
            float3 turn = omega ? collision_spin_for(half, points[k], n) : float3_zero;
            turn.y *= grip;
            const float into = collision_into(rotation, points[k], n, *velocity, omega);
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

// a contact's touching corners (from the centre, in the body's frame): within collision_patch of its deepest, over a
//  solid block for the terrain's (a ledge's edge isn't held up), its face's middle when none is
static int collision_touching(const collision_terrain* terrain, collision_chunk_cache* cache, const obb* body,
        const float4 rotation, const float3 n, const byte dynamic, float3 points[8]) {
    const float patch = collision_patch * terrain->block_scale;
    const float deepest = obb_reach(body, n);
    int count = 0;
    for (int k = 0; k < 8; k++) {
        const float3 corner = obb_corner(body, k);
        const float3 beyond = float3_sub(float3_add(body->centre, corner), float3_scale(n, patch));
        if (-float3_dot(corner, n) >= deepest - patch && (dynamic || collision_point_solid(terrain, cache, beyond))) {
            points[count++] = physics3_world_to_body(rotation, corner);
        }
    }
    if (!count) {
        points[count++] = physics3_world_to_body(rotation, float3_scale(n, -deepest));
    }
    return count;
}

// The contacts' response (doc/design/physics.md Rotations): bodies slide along what they hit, spin and tip from it and
//  settle onto their faces; bounce_lost_force (.x), landing what its landing keeps (collision_landing_bounce)
static void collision_respond(const collision_terrain* terrain, collision_chunk_cache* cache, const collision_result* result,
        const obb* body, const float4 rotation, const float3 up, const float grip, const float landing, float3* velocity,
        float3* omega) {
    float3 points[8];
    for (int i = 0; i < result->count; i++) {
        const float3 n = result->normals[i];
        const int count = collision_touching(terrain, cache, body, rotation, n, result->dynamic & (1 << i), points);
        const float bounce = fabsf(float3_dot(n, up)) > 0.7f ? landing : bounce_lost_force.x;
        collision_impulses(rotation, body->half, points, count, n, bounce, grip, velocity, omega);
    }
}

// a landing's bounce: its Bounce, only landing faster than collision_bounce_min (slower it settles, no endless hops)
#define collision_bounce_min 0.6f
static inline float collision_landing_bounce(ecs* world, entity e, float speed) {
    return zox_has(e, Bounce) && fabsf(speed) > collision_bounce_min ? zox_getv(e, Bounce) : bounce_lost_force.y;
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
    // NOTE: the same dt the physics steps used: zox_delta_time, not flecs' it->delta_time
    //  (that one isn't clamped to max_zox_delta_time on a lag spike, or overridden), and 0
    //  when the physics skipped the frame
    const float sweep_dt = zox_delta_time > zox_physics_max_delta_time ? 0 : (float) zox_delta_time;
    // a body under drag k moved v_end * g / keep this frame (physics_step: v_end = v keep, moved = v g)
    const physics_step ground_step = physics_step_new(ground_friction3, sweep_dt);
    const physics_step air_step = physics_step_new(air_friction3, sweep_dt);
    const float move_scale_ground = ground_step.keep > 0 ? ground_step.g / ground_step.keep : sweep_dt;
    const float move_scale_air = air_step.keep > 0 ? air_step.g / air_step.keep : sweep_dt;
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
        const byte terrain_depth = zox_getv(terrain, NodeDepth);
        const float block_scale = zox_getv(terrain, BlockScale);
        if (block_scale <= 0) {
            continue;
        }
        const float half_block = block_scale * 0.5f;
        const ChunkLinks* chunks = zox_get(terrain, ChunkLinks);
        const collision_terrain terrain_data = { world, blocks, chunks, terrain_depth, block_scale };
        // its box turned with it (doc/design/physics.md Colliders), the axis aligned box round it for the sweep
        obb body = obb_new(position->value, rotation->value, bounds->value);
        const float3 half_extents = obb_bounds(&body);
        // up against its gravity, the nearest axis (+y without any); lifts onto ledges only with gravity
        const float3 gravity = zox_has(e, Gravity3D) ? zox_getv(e, Gravity3D) : float3_zero;
        int up_sign = 1;
        const byte up_axis = physics3_up_axis(gravity, &up_sign);
        const byte can_lift = gravity.x != 0 || gravity.y != 0 || gravity.z != 0;
        float3 up = float3_zero;
        *collision_axis_ptr(&up, up_axis) = (float) up_sign;

        // the move this frame, worked back from the velocity, no stored state (teleports are safe)
        //  - an exact step (see physics/fun) isn't velocity * dt when drag slows it mid frame:
        //      under drag alone it moved v_end * g / keep (exact), see move_scale below
        //  - forces (gravity) leave it off by up to |a| dt^2 / 2: 5cm at 10fps, 1.4mm at 60fps
        //      the start is guessed behind the real one when the force is along the move (a fall,
        //      the sweep covers a little more) and ahead when against it (rising in a jump), well
        //      within the push-out's reach (collision_step_scale * half a block)
        const byte dragged = zox_has(e, Frictioned) && zox_has(e, Acceleration3D);
        float move_scale = dragged ? (grounded->value ? move_scale_ground : move_scale_air) : sweep_dt;
        // by its clock, as the physics stepped it (physics_body_dt): paused, it didn't move; its drag its ground's grip
        const float ground_grip = GroundFriction_ ? GroundFriction_[i].value : 1;
        if (sweep_dt > 0 && (zox_has(e, ClockDelta) || (dragged && ground_grip != 1))) {
            const float body_dt = zox_has(e, ClockDelta) ? zox_getv(e, ClockDelta) : sweep_dt;
            const physics_step body_step = physics_step_new(physics3_drag(grounded->value, ground_grip), body_dt);
            move_scale = dragged ? (body_step.keep > 0 ? body_step.g / body_step.keep : body_dt) : body_dt;
        }
        const float3 move = float3_scale(velocity->value, move_scale);
        float move_max = float_abs(move.x);
        if (float_abs(move.y) > move_max) move_max = float_abs(move.y);
        if (float_abs(move.z) > move_max) move_max = float_abs(move.z);
        float min_half = half_extents.x;
        if (half_extents.y < min_half) min_half = half_extents.y;
        if (half_extents.z < min_half) min_half = half_extents.z;
        const float max_step = collision_step_scale * (half_block < min_half ? half_block : min_half);

        const float3 end = position->value;
        float3 pos = end;
        collision_chunk_cache cache = { 0 };
        byte hit_ground = 0;
        float lifted = 0;   // onto a step or stairs this frame (collision_step_ease)
        byte bounce[3] = { 0, 0, 0 };
        const byte fast = move_max > max_step;

        // Fast: the movement system may have carried the entity through a wall or floor.
        // Go back to where it started and redo the move one axis at a time, stopping at
        // the first solid face. Up goes first, so a falling entity lands before it slides.
        if (fast) {
            pos = float3_subtract(pos, move);
            const byte sweep_order[3] = { up_axis, up_axis == 0 ? 1 : 0, up_axis == 2 ? 1 : 2 };
            for (int o = 0; o < 3; o++) {
                const byte axis = sweep_order[o];
                const float wanted = collision_axis_get(move, axis);
                if (wanted == 0) {
                    continue;
                }
                float distance = wanted;
                const byte blocked = collision_sweep_axis(&terrain_data, &cache, pos, half_extents, axis, &distance);
                *collision_axis_ptr(&pos, axis) += distance;
                if (blocked) {
                    if (axis == up_axis && wanted * (float) up_sign < 0) {
                        hit_ground = 1; // landed on the top face of a block
                        bounce[axis] = 1; // we were moving into that face
                        continue;
                    }
                    // sideways into a block: onto it or round it, the rest of the move (up to a safe step) past it
                    float3 offset;
                    const float rest = wanted - distance;
                    float3 probe = pos;
                    *collision_axis_ptr(&probe, axis) += rest > 0 ? float_min(rest, max_step) : float_max(rest, -max_step);
                    if (axis != up_axis && collision_unblock(&terrain_data, &cache, &body, probe, velocity->value, axis, up_axis, up_sign, can_lift, &offset)) {
                        pos = float3_add(probe, offset);
                        lifted += float_max(0, float3_dot(offset, up));
                        if (collision_axis_get(offset, up_axis) * (float) up_sign > 0) {
                            hit_ground = 1;
                        }
                        continue;
                    }
                    bounce[axis] = 1; // we were moving into that face
                }
            }
        }
#if collision_debug
        const float3 swept = pos;
#endif

        // Push out of anything still overlapping (at normal speed this is the only step, as before).
        body.centre = pos;
        collision_result result = collision_resolve(&terrain_data, &cache, body, up);
        float3 c = result.correction;
        // pushed back sideways off a block it's moving into: onto it or round it instead, if that's clear
        for (byte axis = 0; axis < 3; axis++) {
            float3 offset;
            if (axis != up_axis && collision_axis_get(c, axis) * collision_axis_get(velocity->value, axis) < 0 &&
                    collision_unblock(&terrain_data, &cache, &body, pos, velocity->value, axis, up_axis, up_sign, can_lift, &offset)) {
                c = offset;
                lifted += float_max(0, float3_dot(offset, up));
                result.count = 0;   // onto it or round it, not stopped by it
                if (collision_axis_get(offset, up_axis) * (float) up_sign > 0) {
                    hit_ground = 1;
                }
                break;
            }
        }
        // squeezed from both sides: turned to fit there, if a turn does (a turned body in a door)
        float4 turned;
        if (omega && collision_squeezed(&result, up) &&
                collision_turn_fit(&terrain_data, &cache, float3_add(pos, float3_sub(c, physics3_flatten(c, up))),
                    rotation->value, bounds->value, up, &turned)) {
            rotation->value = turned;
            omega->value = physics3_flatten(omega->value, float4_rotate_float3(quaternion_inverse(turned), up));
            body = obb_new(pos, turned, bounds->value);
            c = float3_zero;
            result = collision_resolve(&terrain_data, &cache, body, up);
            c = result.correction;
        }
        pos = float3_add(pos, c);
        if (result.hit_ground) {
            hit_ground = 1;
        }
        // lifted onto a ledge: its velocity into the ledge's side bounces, as a wall would
        if (!result.count) {
            if (c.x * velocity->value.x < 0) bounce[0] = 1;
            if (c.y * velocity->value.y < 0) bounce[1] = 1;
            if (c.z * velocity->value.z < 0) bounce[2] = 1;
        }
        body.centre = pos;
        collision_dynamic_bodies(world, e, &body, up, &result);
        pos = body.centre;
        if (result.hit_ground) {
            hit_ground = 1;
        }
        // its parts out of blocks too: the body goes with them, not moving into them after
        float3 part_normals[collision_contacts_max];
        int part_count = 0;
        const float3 parts_push = collision_parts(world, &terrain_data, &cache, e, pos, up, part_normals, &part_count);
        if (!collision_box_blocked(&terrain_data, &cache, body, float3_add(pos, parts_push))) {
            pos = float3_add(pos, parts_push);
            for (int k = 0; k < part_count; k++) {
                const float into = float3_dot(velocity->value, part_normals[k]);
                if (into < 0) {
                    velocity->value = float3_sub(velocity->value, float3_scale(part_normals[k], into));
                }
            }
        }

        // Last line of defence: the entity's centre must never be inside a solid block.
        // If it is, it got in some other way (a teleport, a spawn inside terrain, or a movement
        // system that moved it further than velocity * dt). Walk it back the way it came,
        // a quarter block at a time, until its box is clear. If that fails, try straight up.
        if (collision_point_solid(&terrain_data, &cache, pos)) {
            const float step_length = block_scale * 0.25f;
            const float3 stuck = pos;
            byte freed = 0;
            for (int attempt = 0; attempt < 2 && !freed; attempt++) {
                float3 back = float3_zero; // straight up
                *collision_axis_ptr(&back, up_axis) = (float) up_sign * step_length;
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
                    if (!collision_box_blocked(&terrain_data, &cache, body, pos)) {
                        freed = 1;
                        break;
                    }
                }
            }
            if (freed) {
                const float3 fix = float3_subtract(pos, stuck);
                if (fix.x * velocity->value.x < 0) bounce[0] = 1;
                if (fix.y * velocity->value.y < 0) bounce[1] = 1;
                if (fix.z * velocity->value.z < 0) bounce[2] = 1;
            } else {
                pos = stuck;
            }
        }
        position->value = pos;

        // Ground state: grounded -> leaving -> air
        if (hit_ground) {
            grounded->value = ground_state_grounded;
            // its grip: the block just under its feet's middle
            if (GroundFriction_) {
                GroundFriction_[i].value = collision_point_friction(&terrain_data, &cache,
                    float3_sub(pos, float3_scale(up, collision_axis_get(half_extents, up_axis) + half_block * 0.5f)));
            }
        } else if (grounded->value == ground_state_grounded) {
            grounded->value = ground_state_leaving;
        } else if (grounded->value == ground_state_leaving) {
            grounded->value = ground_state_air;
        }

#if collision_debug
        zox_logw("collision [%llu] dt %.4f vel %.3f %.3f %.3f | end %.3f %.3f %.3f | fast %i swept %.3f %.3f %.3f | final %.3f %.3f %.3f | ground %i",
            (unsigned long long) e, sweep_dt,
            velocity->value.x, velocity->value.y, velocity->value.z,
            end.x, end.y, end.z,
            fast, swept.x, swept.y, swept.z,
            pos.x, pos.y, pos.z,
            hit_ground);
#endif

        // what a bounce keeps: along up its landing's (bounce_lost_force.y 0, landings don't bounce, a body's Bounce if
        //  it has one), .x along the others
        const float landing = collision_landing_bounce(world, e, float3_dot(velocity->value, up));
        for (byte axis = 0; axis < 3; axis++) {
            if (bounce[axis]) {
                *collision_axis_ptr(&velocity->value, axis) *= -(axis == up_axis ? landing :
                    (up_axis == 1 ? collision_axis_get(bounce_lost_force, axis) : bounce_lost_force.x));
            }
        }
        // each contact stops its point moving into it, sliding along it, and turns the body (collision_respond)
        body.centre = pos;
        const float grip = hit_ground && zox_has(e, Balanced) ? collision_grip : 1;
        collision_respond(&terrain_data, &cache, &result, &body, rotation->value, up, grip, landing,
            &velocity->value, omega ? &omega->value : NULL);
        collision_step_ease(world, e, rotation->value, lifted, up);
        if (hit_ground) {
            collision_feet(world, &terrain_data, &cache, e, float3_sub(pos, float3_scale(up, collision_axis_get(half_extents, up_axis))),
                up_axis, up_sign);
        }
    }
    zox_sys_on_end();
} zoxd_system(terrain_collision_system);
