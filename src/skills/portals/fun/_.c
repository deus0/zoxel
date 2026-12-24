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

// opens a caster's portal in a slot where a ball going `way` landed, or moves the one they had: 0 if there's no room, and
//  whatever they had stays as it was
//  - its up is the world's on a wall, on a floor or a ceiling the way the ball went
entity portal_cast_open(ecs* world, entity caster, byte slot, entity terrain, float3 point, float3 normal, float3 way) {
    if (float3_length(normal) < 0.5f) {
        return 0;   // shot from inside a wall
    }
    const byte level = fabsf(normal.y) > 0.7f;
    float3 up = level ? (float3) { way.x, 0, way.z } : (float3) { 0, 1, 0 };
    if (float3_length(up) < 0.001f) {
        up = (float3) { 0, 0, 1 };
    }
    quad3 q = { point, quaternion_from_normal_up(normal, float3_normalize(up)), float2_multiply_float(portal_cast_size, 0.5f) };
    entity e = portal_cast_of(world, caster, slot);
    if (!portal_surface_fit(world, terrain, &q, e)) {
        return 0;
    }
    if (zox_valid(e) && zox_get_link(world, e, TerrainLink) == terrain) {
        portal_place(world, e, q.position, q.rotation);
        return e;
    }
    if (zox_valid(e)) {
        zox_delete(e);      // left in another world
    }
    e = spawn_portal(world, prefab_portal_cast, 0, q.position, q.rotation, portal_cast_size, portal_cast_colors[slot], 0);
    zox_setv(e, PortalSlot, slot);
    zox_link(world, e, TerrainLink, terrain);
    zox_set_parent_non_fragment(world, e, caster);
    save_identify_child(world, e, caster);      // a saved character's portals are saved too
    const entity other = portal_cast_of(world, caster, !slot);
    if (zox_valid(other) && zox_get_link(world, other, TerrainLink) == terrain) {
        portals_link(world, e, other);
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
