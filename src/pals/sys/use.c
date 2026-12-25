// A pal used from its owner's action bar: stored, its ball's thrown and it comes out where that comes to rest; out, its
//  ball's held up and beams it back in

// why it did nothing, a player's to read, or NULL
const char* pal_use(ecs* world, entity user, entity pal) {
    const entity owner = zox_get_link(world, pal, PalOwner);
    if (owner != pal_owner_of(world, user)) {
        return "That's not your pal";
    }
    const byte waits = zox_has(pal, PalUsedAt) && zox_current_time - zox_getv(pal, PalUsedAt) < pal_use_wait;
    zox_setv(pal, PalUsedAt, zox_current_time);     // while the button's held it's the same use
    if (waits) {
        return NULL;
    }
    const byte out = zox_has(pal, PalSummoned);
    const char* why = out ? NULL : pal_summon_refusal(world, owner, pal);
    if (why) {
        return why;
    }
    const entity kind = zox_get_link(world, pal, ActionHeld);
    if (!zox_valid(kind)) {
        return pal_toggle(world, owner, pal);
    }
    const entity ball = spawn_zoxball_of(world, kind, user, zoxball_hand(world, user));
    zox_link(world, ball, ZoxballPal, pal);
    if (out) {
        zox_add(ball, ZoxballBeaming);
        look_at(world, user, pal);
        zoxball_hand_empty(world, user, pal_beam_hand_time);
        return NULL;
    }
    zox_add(ball, ZoxballInHand);
    if (zox_valid(get_skeleton(world, user))) {
        skeleton_swing_begin(world, user, pal, zox_current_time, zoxball_swing, zox_swing_throw, float3_zero);
        zoxball_hand_empty(world, user, zoxball_hand_time);
    }
    return NULL;
}

void pal_use_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TriggerActionA);
    zox_sys_in(ActiveAction);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TriggerActionA, trigger);
        zox_sys_i(ActiveAction, action);
        if (trigger->value != zox_dirty_active || !zox_valid(action->value) || !zox_has(action->value, PalOrder) || zox_has(e, Dead)) {
            continue;
        }
        const char* why = pal_use(world, e, action->value);
        if (why) {
            zoxball_words(world, why, zoxball_burst_color,
                float3_add(zoxball_hand(world, e), float4_rotate_float3(zox_getv(e, Rotation3D), (float3) { 0, 0, 1 })));
        }
    }
    zox_sys_on_end();
} zoxd_system(pal_use_system);

// landed with its pal: rolls to rest, opens, it's out there; then the empty ball shrinks away
void zoxball_settle_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Velocity3D);
    zox_sys_in(Grounded);
    zox_sys_in(ClockDelta);
    zox_sys_out(ZoxballTime);
    zox_sys_out(ZoxballBeats);
    zox_sys_out(ZoxballOpen);
    zox_sys_out(Scale1);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Velocity3D, velocity);
        zox_sys_i(Grounded, grounded);
        zox_sys_o(ZoxballTime, time);
        zox_sys_o(ZoxballBeats, opened);
        zox_sys_o(ZoxballOpen, open);
        zox_sys_o(Scale1, scale);
        time->value += physics_body_dt(ClockDelta_, i);
        if (!opened->value) {
            if (time->value < pal_ball_settle && !(grounded->value == ground_state_grounded && float3_length(velocity->value) < 0.35f)) {
                continue;
            }
            const entity user = zox_get_link(world, e, ProjectileUser), pal = zox_get_link(world, e, ZoxballPal);
            const char* why = zox_valid(pal) ?
                pal_summon_at(world, zox_get_link(world, pal, PalOwner), pal, position->value, zox_get_link(world, e, ZoxballFoe)) : "Not now";
            if (why) {
                zoxball_words(world, why, zoxball_burst_color, position->value);
            }
            zoxball_physics(world, e, 0);
            zox_setv(e, Rotation3D, zoxball_upright(float4_rotate_float3(zox_valid(user) ? zox_getv(user, Rotation3D) : quaternion_identity, (float3) { 0, 0, 1 })));
            opened->value = 1;
            time->value = 0;
        }
        open->value = float_min(1, time->value / pal_ball_open_time);
        scale->value = 1 - zox_ease_between(zox_ease_in_back, pal_ball_gone_time - 0.25f, pal_ball_gone_time, time->value);
        if (time->value > pal_ball_gone_time) {
            zox_delete(e);
        }
    }
    zox_sys_on_end();
} zoxd_system(zoxball_settle_system);

// a beam for this frame: a white line, and a ring of lines round it in the ball's colour, wound on as it runs
static void zoxball_beam(ecs* world, float3 from, float3 to, color c) {
    const float3 way = float3_normalize(float3_sub(to, from));
    const float3 side = float3_normalize(float3_cross(way, fabsf(way.y) > 0.9f ? (float3) { 1, 0, 0 } : float3_up)), over = float3_cross(side, way);
    spawn_line3c(world, from, to, 10, 0.01, color_rgb_white);
    for (int i = 0; i < pal_beam_lines; i++) {
        const float a = i * 2 * (float) M_PI / pal_beam_lines + (float) fmod(zox_current_time * 14, 2 * M_PI);
        const float3 off = float3_add(float3_scale(side, cosf(a) * pal_beam_width), float3_scale(over, sinf(a) * pal_beam_width));
        spawn_line3c(world, float3_add(from, off), float3_add(to, float3_scale(off, 0.4f)), 8, 0.01, color_to_color_rgb(c));
    }
}

// held out on the palm, at its pal, open: a beam from it to its pal, that shrinks along it into the ball (sys/recall.c); shut on it, then gone
void zoxball_beam_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ClockDelta);
    zox_sys_out(ZoxballTime);
    zox_sys_out(ZoxballBeats);
    zox_sys_out(ZoxballOpen);
    zox_sys_out(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(ZoxballTime, time);
        zox_sys_o(ZoxballBeats, beat);
        zox_sys_o(ZoxballOpen, open);
        zox_sys_o(Position3D, position);
        time->value += physics_body_dt(ClockDelta_, i);
        const entity user = zox_get_link(world, e, ProjectileUser), pal = zox_get_link(world, e, ZoxballPal);
        if (!zox_valid(user) || !zox_valid(pal)) {
            zox_delete(e);
            continue;
        }
        const entity skeleton = get_skeleton(world, user);
        if (zox_valid(skeleton) && (beat->value < 2 || time->value < pal_beam_shut)) {
            skeleton_palm_out(world, skeleton, beat->value && zox_has(pal, PalFrom) ? zox_getv(pal, PalFrom) : zox_getv(pal, Position3D), 0.1f);
        }
        float4 turn;
        position->value = zoxball_palm(world, user, &turn);
        zox_setv(e, Rotation3D, turn);
        zox_setv(e, Scale1, zoxball_held / (2 * zoxball_radius));    // as small as it's held
        if (beat->value < 2) {
            open->value = beat->value ? 1 : float_min(1, time->value / pal_beam_wait);
        }
        if (!beat->value && time->value >= pal_beam_wait) {
            pal_dismiss(world, pal);
            beat->value = 1;
            time->value = 0;
        } else if (beat->value == 1) {
            if (zox_has(pal, PalRecalled)) {
                zoxball_beam(world, position->value, zox_getv(pal, Position3D), zox_getv(e, Color));
                zox_setv(e, ZoxballGlow, 1);
            } else if (time->value > 0.1f) {
                if (looking_at(world, user) == pal) {
                    look_at(world, user, 0);
                }
                beat->value = 2;
                time->value = 0;
            }
        } else if (beat->value == 2) {
            open->value = 1 - float_min(1, time->value / pal_beam_shut);
            if (time->value > pal_beam_end) {
                zox_delete(e);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(zoxball_beam_system);
