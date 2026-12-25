// called in: it shrinks along a stream of motes into its owner's hand, then it's put away (stored: nothing of it runs)
void pal_recall_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PalFrom);
    zox_sys_out(PalRecalled);
    zox_sys_out(Position3D);
    zox_sys_out(Velocity3D);
    zox_sys_out(Scale1);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PalFrom, from);
        zox_sys_o(PalRecalled, time);
        zox_sys_o(Position3D, position);
        zox_sys_o(Velocity3D, velocity);
        zox_sys_o(Scale1, scale);
        time->value += zox_has(e, ClockDelta) ? zox_getv(e, ClockDelta) : (float) zox_delta_time;
        const entity owner = zox_get_link(world, e, PalOwner), character = pal_owner_character(world, owner);
        float4 turn;
        const float3 to = character ? zoxball_palm(world, character, &turn) : from->value;
        const float t = float_min(1, time->value / pal_recall_time);
        position->value = float3_lerp(from->value, to, t * t);
        velocity->value = float3_zero;
        scale->value = float_max(0.03f, 1 - zox_ease_between(zox_ease_in_out, 0.1f, 1, t));
        zoxball_motes(world, position->value, float3_scale(zox_getv(e, Bounds3D), scale->value), to, pal_ball_color(world, e), 2, 0.16f);
        if (t < 1) {
            continue;
        }
        zoxball_sparks(world, to, pal_ball_color(world, e), 10, 1.4f, 0.3f);
        spawn_sound_effect_data_at(world, &zoxball_sound_shut, to);
        zox_remove(e, PalRecalled);
        zox_remove(e, PalCaptive);
        pal_put_away(world, e);
    }
    zox_sys_on_end();
} zoxd_system(pal_recall_system);
