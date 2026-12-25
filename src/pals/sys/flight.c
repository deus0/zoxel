// it springs back off who it hit, a little up, opening: from here to there (sys/catch.c), clear of the ground's blocks
static float3 zoxball_recoil(ecs* world, entity terrain, float3 at, float3 way) {
    const float3 level = float3_normalize((float3) { way.x, 0.0001f, way.z });
    float3 to = float3_add(at, (float3) { -level.x * zoxball_recoil_back, zoxball_recoil_up, -level.z * zoxball_recoil_back });
    float3 point, normal;
    if (zox_valid(terrain) && voxel_ground_ray(world, terrain, at, to, &point, &normal)) {
        to = float3_lerp(at, point, 0.6f);
    }
    return to;
}

// it has one: held where it stands, the ball springs back facing it
static void zoxball_catch(ecs* world, entity e, entity target, float3 at, float3 way) {
    const entity terrain = zox_get_link(world, e, TerrainLink);
    pal_hold(world, target);
    zox_link(world, e, ZoxballCaptive, target);
    zoxball_physics(world, e, 0);
    zox_setv(e, Rotation3D, zoxball_upright(way));
    zox_setv(e, Position3D, at);
    zox_setv(e, ZoxballFrom, at);
    zox_setv(e, ZoxballTo, zoxball_recoil(world, terrain, at, way));
    zox_setv(e, ZoxballGlow, 1.5f);
    zoxball_stage(world, e, ZoxballFlying, ZoxballCatching);
    zoxball_sparks(world, at, zox_getv(e, Color), 14, 2.6f, 0.35f);
    spawn_sound_effect_data_at(world, &zoxball_sound_hit, at);
}

// one it can't: it knocks off it, its thrower told why
static void zoxball_glance(ecs* world, entity e, float3 at, float3 way, const char* why) {
    zox_setv(e, Velocity3D, ((float3) { -way.x * 2.2f, 2.4f, -way.z * 2.2f }));
    zoxball_stage(world, e, ZoxballFlying, ZoxballMissed);
    zoxball_words(world, why, color_white, at);
    spawn_sound_effect_data_at(world, &zoxball_sound_land, at);
}

// one with a pal in it: off a foe it knocks back and up, to land beside them, and they're its pal's to fight
static void zoxball_knock(ecs* world, entity e, entity foe, float3 at, float3 way) {
    zox_link(world, e, ZoxballFoe, foe);
    zox_setv(e, Velocity3D, ((float3) { -way.x * pal_ball_bounce_back, pal_ball_bounce_up, -way.z * pal_ball_bounce_back }));
    zoxball_sparks(world, at, zox_getv(e, Color), 10, 2, 0.3f);
    spawn_sound_effect_data_at(world, &zoxball_sound_hit, at);
}

// a thrown ball: catches the first character it meets on its way since last frame; one that lands is a miss
void zoxball_flight_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Velocity3D);
    zox_sys_in(Grounded);
    zox_sys_in(ClockDelta);
    zox_sys_out(ZoxballTime);
    zox_sys_out(ZoxballFrom);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Velocity3D, velocity);
        zox_sys_i(Grounded, grounded);
        zox_sys_o(ZoxballTime, time);
        zox_sys_o(ZoxballFrom, from);
        time->value += physics_body_dt(ClockDelta_, i);
        const entity thrower = zox_get_link(world, e, ProjectileUser), terrain = zox_get_link(world, e, TerrainLink);
        const float speed = float3_length(velocity->value);
        float along;
        const float3 move = float3_sub(position->value, from->value);
        const entity target = zoxball_sweep(world, terrain, thrower, from->value, position->value, zoxball_radius + zoxball_hit_margin, &along);
        const byte carries = zox_is_linked_any(world, e, ZoxballPal);
        if (target && carries && float3_length(move) > 0 && !zox_is_linked_any(world, e, ZoxballFoe) && !combat_allies(world, thrower, target)) {
            const float3 way = float3_normalize(move);
            zoxball_knock(world, e, target, float3_add(from->value, float3_scale(way, along)), way);
            from->value = position->value;
            continue;
        }
        if (target && !carries && float3_length(move) > 0) {
            const float3 way = float3_normalize(move), at = float3_add(from->value, float3_scale(way, along));
            const char* why = capture_refusal(world, target);
            if (why) {
                zoxball_glance(world, e, at, way, why);
            } else {
                zoxball_catch(world, e, target, at, way);
            }
            continue;
        }
        from->value = position->value;
        if (zox_valid(terrain) && speed > 0.01f) {
            const float3 way = float3_scale(velocity->value, 1 / speed);
            const float reach = speed * float_min((float) zox_delta_time, 0.1f) + zoxball_radius;
            if (projectile_portal(world, e, terrain, position->value, way, reach)) {
                from->value = zox_getv(e, Position3D);
                continue;
            }
        }
        if (grounded->value || time->value > 5) {
            if (carries) {
                zoxball_stage(world, e, ZoxballFlying, ZoxballSettling);
            } else {
                zoxball_stage(world, e, ZoxballFlying, ZoxballMissed);
            }
            spawn_sound_effect_data_at(world, &zoxball_sound_land, position->value);
        }
    }
    zox_sys_on_end();
} zoxd_system(zoxball_flight_system);

// a miss bounces, rolls to rest, then fizzles away
void zoxball_missed_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(ClockDelta);
    zox_sys_out(ZoxballTime);
    zox_sys_out(Scale1);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_o(ZoxballTime, time);
        zox_sys_o(Scale1, scale);
        time->value += physics_body_dt(ClockDelta_, i);
        scale->value = 1 - zox_ease_between(zox_ease_in_back, zoxball_miss_time, zoxball_miss_time + 0.25f, time->value);
        if (time->value > zoxball_miss_time + 0.25f) {
            zoxball_sparks(world, position->value, zox_getv(e, Color), 8, 1.2f, 0.4f);
            zox_delete(e);
        }
    }
    zox_sys_on_end();
} zoxd_system(zoxball_missed_system);
