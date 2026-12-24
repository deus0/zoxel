// a caster's portal in a slot, 0 for none: its child, saved and gone with it
entity portal_cast_of(ecs* world, entity caster, byte slot) {
    entity found = 0;
    iter it = zox_children(world, caster);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has(e, Portal) && zox_has(e, PortalSlot) && zox_getv(e, PortalSlot) == slot) {
                found = e;
            }
        }
    }
    return found;
}

// a caster's portals' size: whole blocks, its body goes in (a person's one across, two up), a doorway without a body
static float2 portal_cast_size(ecs* world, entity caster, float scale) {
    if (!zox_has(caster, Bounds3D)) {
        return portal_door_size;
    }
    const float3 half = zox_getv(caster, Bounds3D);
    const float across = roundf(float_max(half.x, half.z) * 2 / scale), up = ceilf(half.y * 2 / scale - 0.1f);
    return (float2) { float_max(1, across) * scale, float_max(1, up) * scale };
}

// has it room right where it is
static byte portal_cast_fits(ecs* world, entity terrain, quad3 q, float scale, entity except) {
    const float3 at = q.position;
    return portal_surface_fit(world, terrain, &q, scale, except) && float3_distance(at, q.position) < scale * 0.1f;
}

// a wall's a block off the floor stands on it: shot at eye height it isn't jumped into
static void portal_cast_settle(ecs* world, entity terrain, quad3* q, float scale, entity except) {
    quad3 low = *q, lower = *q;
    low.position.y -= scale;
    lower.position.y -= scale * 2;
    if (portal_cast_fits(world, terrain, low, scale, except) && !portal_cast_fits(world, terrain, lower, scale, except)) {
        *q = low;
    }
}

// opens a caster's portal in a slot where a ball going `way` landed, the one they had closes: 0 if there's no room, and
//  whatever they had stays as it was
//  - on the blocks' grid, its size (portal_cast_size) whole blocks
//  - its up is the world's on a wall, on a floor or a ceiling the way the ball went, along the blocks
entity portal_cast_open(ecs* world, entity caster, byte slot, entity terrain, float3 point, float3 normal, float3 way) {
    if (float3_length(normal) < 0.5f) {
        return 0;   // shot from inside a wall
    }
    const byte level = fabsf(normal.y) > 0.7f;
    const float3 up = !level ? (float3) { 0, 1, 0 } : fabsf(way.x) > fabsf(way.z) ? (float3) { way.x > 0 ? 1 : -1, 0, 0 } :
        (float3) { 0, 0, way.z < 0 ? -1 : 1 };
    const float scale = zox_getv(terrain, BlockScale);
    const float2 size = portal_cast_size(world, caster, scale);
    quad3 q = { point, quaternion_from_normal_up(normal, up), float2_multiply_float(size, 0.5f) };
    q = quad3_snap(&q, scale);
    const entity old = portal_cast_of(world, caster, slot);
    if (!portal_surface_fit(world, terrain, &q, scale, old)) {
        return 0;
    }
    if (!level) {
        portal_cast_settle(world, terrain, &q, scale, old);
    }
    const entity e = spawn_portal(world, prefab_portal_cast, 0, q.position, q.rotation, size, portal_cast_colors[slot], 0);
    portal_open_in(world, e);
    zox_setv(e, PortalSlot, slot);
    zox_link(world, e, TerrainLink, terrain);
    zox_set_parent_non_fragment(world, e, caster);
    save_identify_child(world, e, caster);      // a saved character's portals are saved too
    const entity other = portal_cast_of(world, caster, !slot);
    const byte linked = zox_valid(other) && zox_get_link(world, other, TerrainLink) == terrain;
    if (linked) {
        portals_link(world, e, other);
    }
    if (zox_valid(old) && linked) {
        portal_shrink(world, old);
    } else if (zox_valid(old)) {
        portal_close(world, old);
    }
    return e;
}

// where a user shoots from and which way: along its view, from beside it (a camera behind it doesn't shoot its back), or
//  at what an npc aims at (RaycastAim)
static void portal_cast_aim(ecs* world, entity user, float3* position, float4* rotation) {
    const float3 body = zox_getv(user, Position3D);
    const entity camera = zox_get_link(world, user, CameraLink);
    *position = body;
    *rotation = zox_getv(user, Rotation3D);
    if (zox_has(user, RaycastAim)) {
        *rotation = quaternion_from_between_vectors((float3) { 0, 0, -1 }, float3_normalize(float3_sub(zox_getv(user, RaycastAim), body)));
    } else if (zox_valid(camera)) {
        *rotation = zox_getv(camera, Rotation3D);
        const float3 eye = zox_getv(camera, Position3D), way = float4_rotate_float3(*rotation, (float3) { 0, 0, -1 });
        *position = float3_add(eye, float3_scale(way, float_max(0, float3_dot(float3_sub(body, eye), way))));
    }
}
