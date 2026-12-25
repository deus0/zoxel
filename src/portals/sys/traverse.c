/*
Bodies going through portals

A body by an open portal gets a way through the blocks behind it (ColliderHole, its alone), so it walks or falls in as if
they weren't there; the wall is solid to it when the other side has no room, or isn't loaded. Its point (its eye in first
person, else its middle) crossing the portal is it gone through: carried to the other side with its rotation and velocity,
its hole now the one it's coming out of (PortalExit), until all of it is out.

The point is followed from the frame before (PortalPoint), so a fast body can't step over a portal, and it's carried
portal_lead early, back only twice that far behind: standing in a portal it doesn't flicker between the two.

An eye moves without its body: a head settling as it stops, or turned round. Behind the portal it came out of like that, it
isn't taken back: its body's moved out by as much instead, unless it's going back itself.
*/

// an open portal and the one it leads to
typedef struct {
    entity e, other, terrain;
    quad3 in, out;
} portal_door;

// Traversed lasts until the merge its observers run at
void portal_traversed_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_remove(it->entities[i], PortalTraversed);
    }
}

// a velocity out of a portal: against its gravity (out of a floor), at least enough to clear it
static inline float3 portal_exit_velocity(float3 velocity, float3 gravity, float3 normal, float rise) {
    const float pull = -float3_dot(gravity, normal);
    const float least = pull > 0 && rise > 0 ? sqrtf(2 * pull * rise) : 0;
    const float speed = float3_dot(velocity, normal);
    return speed < least ? float3_add(velocity, float3_scale(normal, least - speed)) : velocity;
}

static inline int portal_doors_count(ecs* world, query* query) {
    int count = 0;
    zox_sys_query_begin();
    while (zox_sys_query_loop()) {
        count += it2.count;
    }
    return count;
}

// the open portals, where they are now: how many
static int portal_doors_get(ecs* world, query* query, portal_door* doors, int most) {
    int count = 0;
    zox_sys_query_begin();
    while (zox_sys_query_loop()) {
        for (int i = 0; i < it2.count; i++) {
            const entity e = it2.entities[i];
            const entity other = zox_get_link(world, e, PortalLink);
            if (count < most && zox_valid(other)) {
                doors[count++] = (portal_door) { e, other, zox_get_link(world, e, TerrainLink), portal_quad(world, e), portal_quad(world, other) };
            }
        }
    }
    return count;
}

void portal_traverse_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    const int portals = portal_doors_count(world, query);
    portal_door doors[portals + 1];     // none left: the bodies by the last still lose their holes
    const int count = portal_doors_get(world, query, doors, portals);
    const float dt = (float) zox_delta_time;
    zox_sys_begin();
    zox_sys_in(Bounds3D);
    zox_sys_out(Position3D);
    zox_sys_out(Rotation3D);
    zox_sys_out(Velocity3D);
    zox_sys_in(PortalPoint);
    if (!count && !PortalPoint_) {
        zox_sys_on_end();
        return;
    }
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Bounds3D, bounds);
        zox_sys_o(Position3D, position);
        zox_sys_o(Rotation3D, rotation);
        zox_sys_o(Velocity3D, velocity);
        obb box = obb_new(position->value, rotation->value, bounds->value);
        const float ahead = float3_length(velocity->value) * dt * 2;
        const entity terrain = zox_get_link(world, e, TerrainLink);
        // the ones it's by: near enough to reach before the frame after next
        const float size = float3_length(bounds->value);
        byte by = 0;
        for (int d = 0; d < count && !by; d++) {
            const float3 local = quad3_local(&doors[d].in, position->value);
            by = doors[d].terrain == terrain && fabsf(local.x) < doors[d].in.half.x + size + ahead && fabsf(local.y) < doors[d].in.half.y + size + ahead &&
                fabsf(local.z) < size + ahead + 0.5f;
        }
        if (!by) {
            if (PortalPoint_) {
                zox_remove(e, PortalPoint);
                zox_remove(e, ColliderHole);
                zox_set_link(world, e, PortalExit, 0);
                mesh_split_set(world, e, NULL);
            }
            continue;
        }
        const portal_eye eye = portal_body_eye(world, e);
        float3 point = portal_body_point(&eye, position->value, rotation->value);
        const float3 last = PortalPoint_ ? PortalPoint_[i].value : point;
        entity exit = zox_get_link(world, e, PortalExit);
        for (int d = 0; d < count && eye.camera && zox_valid(exit); d++) {
            const float3 normal = quad3_normal(&doors[d].in);
            const float behind = -quad3_local(&doors[d].in, point).z - portal_lead;
            if (doors[d].e == exit && behind > 0 && float3_dot(velocity->value, normal) > -portal_back_speed) {
                const float3 out = float3_scale(normal, behind);
                position->value = float3_add(position->value, out);
                point = float3_add(point, out);
                box.centre = position->value;
            }
        }
        // the first it crosses
        const portal_door* through = NULL;
        float soonest = 2;
        for (int d = 0; d < count; d++) {
            if (doors[d].terrain != terrain) {
                continue;   // another world's
            }
            quad3 q = doors[d].in;
            const float lead = doors[d].e == exit ? -2 * portal_lead : portal_lead;
            q.position = float3_add(q.position, float3_scale(quad3_normal(&q), lead));
            const float t = quad3_crossing(&q, last, point);
            if (t >= 0 && t < soonest) {
                soonest = t;
                through = &doors[d];
            }
        }
        if (through) {
            const quad3* in = &through->in;
            const quad3* out = &through->out;
            const float4 turn = quad3_turn(in, out);
            obb there = obb_new(quad3_carry(in, out, position->value), quaternion_rotate(turn, rotation->value), bounds->value);
            if (through->e == exit || portal_exit_clear(world, terrain, out, there)) {
                const float3 gravity = zox_has(e, Gravity3D) ? zox_getv(e, Gravity3D) : float3_zero;
                const float3 normal = quad3_normal(out);
                const float3 from = position->value;
                const float4 rotation_from = rotation->value;
                rotation->value = portal_body_turn(world, e, &eye, turn, rotation->value, physics3_up(gravity));
                there = obb_new(position->value, rotation->value, bounds->value);
                position->value = float3_sub(quad3_carry(in, out, point), float4_rotate_float3(rotation->value, eye.offset));
                position->value = portal_fit(out, &there, position->value);
                const float behind = obb_reach(&there, normal) - quad3_local(out, position->value).z;
                velocity->value = portal_exit_velocity(float4_rotate_float3(turn, velocity->value), gravity, normal, behind + portal_exit_rise);
                if (zox_has(e, FaceDirection) && float3_length(zox_getv(e, FaceDirection)) > 0) {
                    zox_setv(e, FaceDirection, float4_rotate_float3(rotation->value, (float3) { 0, 0, 1 }));
                }
                portal_orbit_turn(world, e, from, rotation_from, position->value, rotation->value);
                point = portal_body_point(&eye, position->value, rotation->value);
                box = obb_new(position->value, rotation->value, bounds->value);
                exit = through->other;
                zox_link(world, e, PortalExit, exit);
                zox_add(e, PortalTraversed);
            }
        }
        zox_setv(e, PortalPoint, point);
        // its hole: the portal it's coming out of, else the nearest it could go in
        const portal_door* hole = NULL;
        float nearest = FLT_MAX;
        for (int d = 0; d < count; d++) {
            if (doors[d].terrain != terrain) {
                continue;
            }
            const quad3* q = &doors[d].in;
            const float3 local = quad3_local(q, box.centre);
            const float reach = obb_reach(&box, quad3_normal(q));
            const byte across = fabsf(local.x) < q->half.x + size && fabsf(local.y) < q->half.y + size;
            if (doors[d].e == exit) {
                if (across && local.z < reach + portal_lead && local.z > -reach - ahead - 0.5f) {
                    hole = &doors[d];
                    break;
                }
                exit = 0;
                zox_set_link(world, e, PortalExit, 0);
            } else if (across && quad3_local(q, point).z >= 0 && local.z < reach + ahead + 0.25f && local.z < nearest) {
                nearest = local.z;
                hole = &doors[d];
            }
        }
        const obb there = hole ? obb_new(quad3_carry(&hole->in, &hole->out, position->value),
            quaternion_rotate(quad3_turn(&hole->in, &hole->out), rotation->value), bounds->value) : box;
        if (hole && (hole->e == exit || portal_exit_clear(world, terrain, &hole->out, there))) {
            zox_setv(e, ColliderHole, portal_hole(&hole->in, &box, point, zox_valid(terrain) && zox_has(terrain, BlockScale) ? zox_getv(terrain, BlockScale) : 0,
                size * 2 + ahead + 0.5f));
            const MeshSplit split = portal_body_split(&hole->in, &hole->out);
            mesh_split_set(world, e, &split);
        } else if (zox_has(e, ColliderHole)) {
            zox_remove(e, ColliderHole);
            mesh_split_set(world, e, NULL);
        }
    }
    zox_sys_on_end();
} zoxd_system(portal_traverse_system);
