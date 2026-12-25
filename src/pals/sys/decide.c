// it held: there for its thrower to pick up, theirs then (sys/collect.c)
static void zoxball_seal(ecs* world, entity e, entity captive, float3 at) {
    char words[96], name[64];
    snprintf(words, sizeof(words), "Caught %s!", pal_name(world, captive, name, sizeof(name)));
    zoxball_words(world, words, zoxball_caught_color, at);
    zoxball_sparks(world, at, zoxball_caught_color, 26, 2.8f, 0.8f);
    zoxball_ring(world, at, zoxball_caught_color, 28, 1.8f, 0.8f, 0.6f);
    spawn_sound_effect_data_at(world, &zoxball_sound_shut, at);
    spawn_sound_effect_data_at(world, &zoxball_sound_caught, at);
    zoxball_stage(world, e, ZoxballDeciding, ZoxballSealed);
}

// it didn't: the ball bursts, and who was in it leaps back out to where it stood, at its thrower
static void zoxball_burst(ecs* world, entity e, entity captive, float3 at) {
    zoxball_sparks(world, at, zox_getv(e, Color), 18, 3.4f, 0.6f);
    zoxball_sparks(world, at, zoxball_burst_color, 18, 2.4f, 0.5f);
    zoxball_ring(world, at, zoxball_burst_color, 24, 3, 0.2f, 0.3f);
    spawn_sound_effect_data_at(world, &zoxball_sound_burst, at);
    if (zox_valid(captive)) {
        pal_bring_out(world, captive, at, zox_getv(captive, PalSpot));
        zoxball_words(world, "Broke free!", zoxball_burst_color, at);
        const entity thrower = zox_get_link(world, e, ProjectileUser);
        if (zox_valid(thrower) && zox_has(captive, CombatState)) {
            combat_on_hit(world, captive, thrower);
        }
    }
    zox_delete(e);
}

// left lying: it opens, and who was in it is let go where it stood, wild again and no one's foe; with the land there gone
//  (its thrower far off) so is it, as any npc of it, its home's to make again
static void zoxball_free(ecs* world, entity e, entity captive, float3 at) {
    const color c = zox_getv(e, Color);
    zoxball_sparks(world, at, c, 16, 2.4f, 0.5f);
    zoxball_ring(world, at, c, 20, 2, 0.3f, 0.35f);
    spawn_sound_effect_data_at(world, &zoxball_sound_open, at);
    if (zox_valid(captive)) {
        const entity terrain = zox_get_link(world, captive, TerrainLink);
        const float3 spot = zox_getv(captive, PalSpot);
        if (zox_valid(terrain) && zox_has(terrain, ChunkLinks) && zox_has(terrain, BlockScale) &&
            terrain_voxel_at(world, terrain, real_position_to_block_position(spot, zox_getv(terrain, BlockScale))) < 0) {
            zox_delete(captive);
        } else {
            pal_bring_out(world, captive, at, spot);
            zoxball_words(world, "It got away", c, at);
        }
    }
    zox_delete(e);
}

// A settled ball wobbles, once a beat, over on one side and back, then the other: held through zoxball_wobbles it's
//  caught; one it won't hold shudders harder and harder, its lid straining, and bursts
void zoxball_decide_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(ClockDelta);
    zox_sys_in(ZoxballHolds);
    zox_sys_out(ZoxballTime);
    zox_sys_out(ZoxballBeats);
    zox_sys_out(ZoxballOpen);
    zox_sys_out(ZoxballTilt);
    zox_sys_out(ZoxballGlow);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(ZoxballHolds, holds);
        zox_sys_o(ZoxballTime, time);
        zox_sys_o(ZoxballBeats, beats);
        zox_sys_o(ZoxballOpen, open);
        zox_sys_o(ZoxballTilt, tilt);
        zox_sys_o(ZoxballGlow, glow);
        time->value += physics_body_dt(ClockDelta_, i);
        const entity captive = zox_get_link(world, e, ZoxballCaptive);
        const float t = time->value - zoxball_wobble_wait;
        if (t < 0) {
            continue;
        }
        const int beat = (int) (t / zoxball_wobble_beat);
        const float in = t - beat * zoxball_wobble_beat;
        if (!zox_valid(captive)) {
            zoxball_burst(world, e, 0, position->value);
            continue;
        }
        if (beat >= holds->value && holds->value < zoxball_wobbles) {
            const float strain = in / zoxball_strain_time;
            if (strain >= 1 || beat > holds->value) {
                zoxball_burst(world, e, captive, position->value);
                continue;
            }
            tilt->value = (float2) { 0.3f * strain * sinf(in * 70), 0.22f * strain * sinf(in * 57) };
            open->value = 0.22f * strain * (0.6f + 0.4f * sinf(in * 45));
            glow->value = 1 + 2 * strain;
            continue;
        }
        if (beat >= zoxball_wobbles) {
            tilt->value = float2_zero;
            glow->value = 4;
            if (!zox_valid(zox_get_link(world, e, ProjectileUser))) {
                zoxball_burst(world, e, captive, position->value);  // no one's to be
                continue;
            }
            zoxball_seal(world, e, captive, position->value);
            continue;
        }
        if (beat >= beats->value) {
            beats->value = beat + 1;
            glow->value = 1.2f + 0.5f * beat;
            spawn_sound_effect_data_at(world, &zoxball_sound_wobble, position->value);
            zoxball_sparks(world, position->value, zox_getv(e, Color), 4, 1, 0.3f);
        }
        const float w = in / zoxball_wobble_length;
        const float side = beat & 1 ? -1 : 1;
        tilt->value = (float2) { w < 1 ? side * zoxball_wobble_angle * sinf(w * 2 * (float) M_PI) * (1 - w * 0.6f) : 0, 0 };
    }
    zox_sys_on_end();
} zoxd_system(zoxball_decide_system);
