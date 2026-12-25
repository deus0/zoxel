// who a ball can catch: a living character no one owns and no ball has, not a player, nor a ghost (there's no body)
//  - why not is a player's to read, NULL if it can
const char* capture_refusal(ecs* world, entity target) {
    if (!zox_valid(target) || !zox_has(target, Character3) || zox_is_disabled(target)) {
        return "nothing to catch";
    }
    if (zox_has(target, PlayerCharacter) || zox_valid(zox_get_link(world, target, PlayerLink))) {
        return "a player can't be caught";
    }
    if (zox_has(target, Dead) || zox_has(target, PreDeath)) {
        return "it's too late for that one";
    }
    if (zox_has(target, Ghost)) {
        return "it goes right through";
    }
    if (zox_is_linked_any(world, target, PalOwner)) {
        return "already a pal";
    }
    if (zox_has(target, PalCaptive) || zox_has(target, PalReleased)) {
        return "already caught";
    }
    return zox_valid(zox_get_child_by_id(world, target, zox_id(StatHealth))) ? NULL : "nothing to catch";
}

// the chance a ball of a power holds this one as it is now
float capture_chance_of(ecs* world, entity target, float power) {
    const entity health = zox_get_child_by_id(world, target, zox_id(StatHealth));
    const entity soul = zox_get_child_by_id(world, target, zox_id(StatSoul));
    const float most = zox_valid(health) ? zox_getv(health, StatValueMax) : 0;
    return capture_chance(most > 0 ? zox_getv(health, StatValue) / most : 1, zox_valid(soul) ? zox_getv(soul, StatValue) : 1, power);
}

// the first character a ball meets moving from one point to another, within `radius` of its box: how far along in
//  `along`, 0 none
//  - by every character near, not the ground's cells: a ball is wide, a ray between two blocks slipped past a slime
entity zoxball_sweep(ecs* world, entity terrain, entity thrower, float3 from, float3 to, float radius, float* along) {
    const float3 move = float3_sub(to, from);
    const float length = float3_length(move);
    if (length <= 0.0001f) {
        return 0;
    }
    const float3 way = float3_scale(move, 1 / length);
    entity found = 0;
    *along = length;
    zox_each_begin(Character3);
        if (e == thrower || zox_is_disabled(e) || zox_has(e, Dead) || !zox_has(e, Bounds3D) || !zox_has(e, Rotation3D) ||
            zox_get_link(world, e, TerrainLink) != terrain)
        {
            continue;
        }
        const float3 extents = calculate_aabb_extents(zox_getv(e, Bounds3D), zox_getv(e, Rotation3D));
        const bounds box = { zox_getv(e, Position3D), float3_add(extents, float3_single(radius)) };
        float enter, leave;
        if (ray_intersects_aabb(from, way, box, &enter, &leave) && enter < *along) {
            *along = enter;
            found = e;
        }
    zox_each_end();
    return found;
}
