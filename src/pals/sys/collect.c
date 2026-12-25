// a ball with a catch: glows softly where it lies, till its thrower comes by, and it's theirs; left (zoxball_free_time)
//  it shakes, then lets it go
void zoxball_sealed_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(ClockDelta);
    zox_sys_out(ZoxballTime);
    zox_sys_out(ZoxballOpen);
    zox_sys_out(ZoxballTilt);
    zox_sys_out(ZoxballGlow);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_o(ZoxballTime, time);
        zox_sys_o(ZoxballOpen, open);
        zox_sys_o(ZoxballTilt, tilt);
        zox_sys_o(ZoxballGlow, glow);
        const float before = time->value;
        time->value += physics_body_dt(ClockDelta_, i);
        if (time->value > 0.8f) {
            glow->value = float_max(glow->value, 0.5f + 0.4f * sinf(time->value * 4));
            if ((int) (time->value * 3) != (int) (before * 3)) {
                zoxball_ring(world, position->value, zoxball_caught_color, 3, 0.15f, 0.7f, 0.9f);
            }
        }
        const entity owner = zox_get_link(world, e, ProjectileUser), captive = zox_get_link(world, e, ZoxballCaptive);
        const float strain = (time->value - (zoxball_free_time - zoxball_free_warn)) / zoxball_free_warn;
        if (strain >= 1) {
            zoxball_free(world, e, captive, position->value);
            continue;
        }
        if (strain > 0) {       // in bursts, a rattle each
            const float shake = strain * float_max(0, sinf(time->value * 7));
            tilt->value = (float2) { 0.3f * shake * sinf(time->value * 60), 0.2f * shake * sinf(time->value * 47) };
            open->value = 0.2f * shake;
            glow->value = float_max(glow->value, 2 * shake);
            if ((int) (time->value * 7 / (2 * M_PI)) != (int) (before * 7 / (2 * M_PI))) {
                spawn_sound_effect_data_at(world, &zoxball_sound_wobble, position->value);
            }
        }
        if (time->value < zoxball_seal_time || !zox_valid(owner) || zox_has(owner, Dead)) {
            continue;
        }
        if (float3_distance(zox_getv(owner, Position3D), position->value) < zoxball_collect_distance) {
            tilt->value = float2_zero;
            open->value = 0;
            if (zox_valid(captive)) {
                pal_own_in(world, pal_owner_of(world, owner), captive, zox_get_link(world, e, ProjectileSkill));
                zox_remove(captive, PalCaptive);
                zox_add(captive, PalIconWanted);
            }
            zoxball_physics(world, e, 0);
            zox_setv(e, ZoxballFrom, position->value);
            zoxball_stage(world, e, ZoxballSealed, ZoxballCollecting);
        }
    }
    zox_sys_on_end();
} zoxd_system(zoxball_sealed_system);

// picked up: leaps to its owner, spinning, and it's put away
void zoxball_collect_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ClockDelta);
    zox_sys_in(ZoxballFrom);
    zox_sys_out(ZoxballTime);
    zox_sys_out(Position3D);
    zox_sys_out(Rotation3D);
    zox_sys_out(Scale1);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZoxballFrom, from);
        zox_sys_o(ZoxballTime, time);
        zox_sys_o(Position3D, position);
        zox_sys_o(Rotation3D, rotation);
        zox_sys_o(Scale1, scale);
        time->value += physics_body_dt(ClockDelta_, i);
        const entity owner = zox_get_link(world, e, ProjectileUser);
        if (!zox_valid(owner)) {
            zox_delete(e);
            continue;
        }
        const float t = float_min(1, time->value / zoxball_collect_time);
        position->value = float3_lerp(from->value, zoxball_hand(world, owner), zox_ease((byte) zox_ease_in_out, t));
        position->value.y += 0.5f * sinf(t * (float) M_PI);
        rotation->value = quaternion_from_axis_angle(float3_up, t * 9);
        scale->value = 1 - 0.6f * t * t;
        if (t < 1) {
            continue;
        }
        const entity pal = zox_get_link(world, e, ZoxballCaptive);
        spawn_sound_effect_data_at(world, &zoxball_sound_collect, position->value);
        zoxball_sparks(world, position->value, zoxball_caught_color, 8, 1.2f, 0.4f);
        if (zox_valid(pal)) {
            game_log_add_name(world, owner, zox_id(GameLogItem), "%s is your pal now", pal);
        }
        zox_delete(e);
    }
    zox_sys_on_end();
} zoxd_system(zoxball_collect_system);
