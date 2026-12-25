// a body's capsule on a smooth terrain: gathers the two, physics3 moves it (physics3_move_capsule)
void poly_capsule_collision_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(Position3D);
    zox_sys_out(Velocity3D);
    zox_sys_out(Grounded);
    const float dt = zox_delta_time > zox_physics_max_delta_time ? 0 : (float) zox_delta_time;
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        // Non-fragmenting links are read on the entity.
        const entity collider = zox_get_link(world, e, ColliderLink);
        const entity terrain = zox_get_link(world, e, TerrainLink);
        collider_heights3 ground;
        if (!zox_valid(collider) || !zox_has(collider, Capsule) || !poly_ground(world, terrain, &ground)) {
            continue;
        }
        const Position3D* origin = zox_get(terrain, Position3D);
        const RadiusFloat* radius = zox_get(collider, RadiusFloat);
        const HeightFloat* height = zox_get(collider, HeightFloat);
        const LocalPosition3D* offset = zox_get(collider, LocalPosition3D);
        if (!origin || !radius || !height || !offset || !(radius->value > 0 && height->value >= 2 * radius->value)) {
            continue;
        }
        zox_sys_o(Position3D, position);
        zox_sys_o(Velocity3D, velocity);
        zox_sys_o(Grounded, grounded);
        float3 centre = float3_add(float3_sub(position->value, origin->value), offset->value);
        const float body_dt = dt > 0 && zox_has(e, ClockDelta) ? zox_getv(e, ClockDelta) : dt;
        const byte was_grounded = grounded->value;
        float3 support;
        grounded->value = physics3_move_capsule(ground, radius->value, height->value * 0.5f - radius->value, body_dt,
            &centre, &velocity->value, &support);
        if (grounded->value && zox_has(e, Frictioned) && zox_has(e, Acceleration3D) &&
            zox_has(e, Gravity3D) && !zox_has(e, DisableGravity)) {
            physics3_hold_slope(&velocity->value, zox_getv(e, Gravity3D), support, was_grounded, body_dt);
        }
        position->value = float3_add(float3_sub(centre, offset->value), origin->value);
        poly_feet(world, e, ground, origin->value, position->value.y + offset->value.y - height->value * 0.5f);
    }
    zox_sys_on_end();
} zoxd_system(poly_capsule_collision_system);
