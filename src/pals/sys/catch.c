// A ball drawing its catch in, by its stage's time (set/_.c): it springs back and opens, the body streams in, turning and
//  shrinking to nothing, the lid snaps shut; it hangs a moment, then falls
void zoxball_catch_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ClockDelta);
    zox_sys_in(ZoxballFrom);
    zox_sys_in(ZoxballTo);
    zox_sys_out(ZoxballTime);
    zox_sys_out(ZoxballOpen);
    zox_sys_out(ZoxballTilt);
    zox_sys_out(ZoxballGlow);
    zox_sys_out(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZoxballFrom, from);
        zox_sys_i(ZoxballTo, to);
        zox_sys_o(ZoxballTime, time);
        zox_sys_o(ZoxballOpen, open);
        zox_sys_o(ZoxballTilt, tilt);
        zox_sys_o(ZoxballGlow, glow);
        zox_sys_o(Position3D, position);
        const float before = time->value, t = before + physics_body_dt(ClockDelta_, i);
        time->value = t;
        const entity captive = zox_get_link(world, e, ZoxballCaptive);
        const color c = zox_getv(e, Color);
        if (!zox_valid(captive)) {      // deleted from under it
            zoxball_physics(world, e, 1);
            open->value = 0;
            zoxball_stage(world, e, ZoxballCatching, ZoxballMissed);
            continue;
        }
        position->value = float3_lerp(from->value, to->value, zox_ease_between(zox_ease_out, 0, zoxball_recoil_time, t));
        open->value = zox_ease_between(zox_ease_out_back, 0.08f, zoxball_draw_start, t) *
            (1 - zox_ease_between(zox_ease_linear, zoxball_draw_end, zoxball_shut_end, t));
        const float drawn = zox_ease_between(zox_ease_linear, zoxball_draw_start, zoxball_draw_end, t);
        tilt->value.y = -0.35f * zox_ease_between(zox_ease_out, 0.05f, zoxball_draw_start, t) * (1 - zox_ease_between(zox_ease_out, zoxball_draw_end, zoxball_shut_end, t));   // leant back, its mouth to it
        if (!zox_is_disabled(captive)) {
            if (before < zoxball_draw_start && t >= zoxball_draw_start) {
                spawn_sound_effect_data_at(world, &zoxball_sound_draw, position->value);
            }
            // slow to give, then all at once; stretched off its feet into a turn round the ball
            const float pull = drawn * drawn * drawn, turn = drawn * 5;
            const float3 spot = zox_getv(captive, PalSpot), half = zox_getv(captive, Bounds3D);
            const float swing = 0.35f * sinf(drawn * (float) M_PI);
            float3 at = float3_lerp(spot, position->value, pull);
            at = float3_add(at, (float3) { cosf(turn) * swing, swing * 0.6f, sinf(turn) * swing });
            zox_getm(captive, Position3D)->value = at;
            zox_getm(captive, Velocity3D)->value = float3_zero;
            if (zox_has(captive, Scale1)) {
                zox_getm(captive, Scale1)->value = float_max(0.03f, 1 - zox_ease_between(zox_ease_in_out, 0.15f, 1, drawn));
            }
            if (drawn > 0) {
                glow->value = 0.6f + drawn;
                zoxball_motes(world, at, float3_scale(half, 1 - pull), position->value, c, 3, 0.18f);
            }
            if (t >= zoxball_draw_end) {
                pal_put_away(world, captive);
            }
        }
        if (before < zoxball_shut_end && t >= zoxball_shut_end) {
            glow->value = 3;
            zoxball_ring(world, position->value, c, 20, 2.4f, 0, 0.3f);
            zoxball_sparks(world, position->value, color_white, 8, 1.8f, 0.3f);
            spawn_sound_effect_data_at(world, &zoxball_sound_shut, position->value);
        }
        if (t >= zoxball_drop_time) {
            open->value = 0;
            tilt->value = float2_zero;
            zoxball_physics(world, e, 1);
            zoxball_stage(world, e, ZoxballCatching, ZoxballDropping);
        }
    }
    zox_sys_on_end();
} zoxd_system(zoxball_catch_system);

// falling shut: bounces till it lies still, then decides
void zoxball_drop_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Velocity3D);
    zox_sys_in(Grounded);
    zox_sys_in(ClockDelta);
    zox_sys_out(ZoxballTime);
    zox_sys_out(ZoxballHolds);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Velocity3D, velocity);
        zox_sys_i(Grounded, grounded);
        zox_sys_o(ZoxballTime, time);
        zox_sys_o(ZoxballHolds, holds);
        time->value += physics_body_dt(ClockDelta_, i);
        const byte settled = grounded->value == ground_state_grounded && fabsf(velocity->value.y) < 0.2f;
        if (!settled && time->value < 4) {      // over an edge, down a hole: it decides falling
            continue;
        }
        const entity captive = zox_get_link(world, e, ZoxballCaptive);
        holds->value = zox_valid(captive) ? capture_holds(capture_chance_of(world, captive, zox_getv(e, ZoxballPower)), randf_range(0, 1)) : 0;
        zox_setv(e, ZoxballBeats, 0);
        zoxball_physics(world, e, 0);
        zoxball_stage(world, e, ZoxballDropping, ZoxballDeciding);
        zoxball_ring(world, float3_sub(position->value, (float3) { 0, zoxball_radius * 0.8f, 0 }), (color) { 200, 200, 200, 160 }, 10, 0.9f, 0.1f, 0.3f);
        spawn_sound_effect_data_at(world, &zoxball_sound_land, position->value);
    }
    zox_sys_on_end();
} zoxd_system(zoxball_drop_system);
