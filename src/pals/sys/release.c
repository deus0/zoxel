// out of a ball: grown back from nothing in a leap to its spot, and landed there itself again (fun/captive.c)
void pal_release_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PalFrom);
    zox_sys_in(PalSpot);
    zox_sys_out(PalReleased);
    zox_sys_out(Position3D);
    zox_sys_out(Velocity3D);
    zox_sys_out(Scale1);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PalFrom, from);
        zox_sys_i(PalSpot, spot);
        zox_sys_o(PalReleased, time);
        zox_sys_o(Position3D, position);
        zox_sys_o(Velocity3D, velocity);
        zox_sys_o(Scale1, scale);
        time->value += zox_has(e, ClockDelta) ? zox_getv(e, ClockDelta) : (float) zox_delta_time;
        const float t = float_min(1, time->value / pal_release_time);
        position->value = float3_lerp(from->value, spot->value, zox_ease((byte) zox_ease_out, t));
        position->value.y += 0.6f * sinf(t * (float) M_PI);
        velocity->value = float3_zero;
        scale->value = float_max(0.05f, zox_ease((byte) zox_ease_out_back, t));
        if (t >= 1) {
            pal_let_go(world, e);
            const float3 feet = { spot->value.x, spot->value.y - zox_getv(e, Bounds3D).y, spot->value.z };
            zoxball_ring(world, feet, (color) { 200, 200, 200, 160 }, 14, 1.3f, 0.2f, 0.35f);
        }
    }
    zox_sys_on_end();
} zoxd_system(pal_release_system);
