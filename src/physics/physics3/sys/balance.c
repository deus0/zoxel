// Balanced: a body holds itself upright on its gravity by a torque (its balance), never by setting its rotation
//  (doc/design/physics.md Rotations): characters stand, a hit or a ledge's corner tips them, they right themselves
//  - the spin that closes its tilt at balance_rate (never more than all of it in a frame, at most balance_spin_max),
//      the torque that lands its spin there this frame with its spin's drag (as character3_turn turns it), up to
//      balance_torque_max: a harder knock than that tips it further before it rights itself
//  - only its tilt: its spin about its own up (its heading) is left to its turning
//  - turned right over (a ceiling's flip): it rolls about its forward, so it faces the way it did
//  - runs before the spin systems, so it turns this frame
#define balance_rate 10.0f           // radians a second of spin for each radian of tilt
#define balance_spin_max 9.0f        // radians a second, a flip in about a third of a second
#define balance_torque_max 400.0f    // radians a second squared

// the torque (its frame) that rights a body turned by `rotation` toward `up`, spinning by `omega` (its frame), at most
//  `fastest` radians a second (standing: balance_spin_max; getting up off the ground, slower: bones/sys/balance.c)
static inline float3 physics3_balance(const float4 rotation, const float3 omega, const float3 up, const physics_step step,
        const float dt, const float fastest) {
    const float3 body_up = float4_rotate_float3(rotation, (float3) { 0, 1, 0 });
    const float d = clampf(float3_dot(body_up, up), -1, 1);
    float3 axis = float3_cross(body_up, up);
    if (float3_length(axis) < 1e-4f) {
        axis = d > 0 ? float3_zero : float4_rotate_float3(rotation, (float3) { 0, 0, 1 });
    }
    const float3 tilt = float3_scale(float3_length(axis) > 0 ? physics3_world_to_body(rotation, float3_normalize(axis)) :
        float3_zero, acosf(d));
    const float rate = float_min(balance_rate, 1 / dt);
    float3 spin = float3_scale(tilt, rate);
    const float speed = float3_length(spin);
    if (speed > fastest) {
        spin = float3_scale(spin, fastest / speed);
    }
    const float3 tilting = { omega.x, 0, omega.z };   // its spin less its turn about its up
    float3 torque = float3_scale(float3_sub(spin, float3_scale(tilting, step.keep)), 1 / step.g);
    const float strength = float3_length(torque);
    if (strength > balance_torque_max) {
        torque = float3_scale(torque, balance_torque_max / strength);
    }
    return torque;
}

void balance3_system(iter* it) {
    zox_sys_on_begin();
    const float dt = (float) zox_delta_time;
    if (!(dt > 0) || dt > zox_physics_max_delta_time) {
        return;
    }
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Gravity3D);
    zox_sys_in(Rotation3D);
    zox_sys_in(Omega3D);
    zox_sys_out(Alpha3D);
    zox_sys_in(ClockDelta);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Gravity3D, gravity);
        zox_sys_i(Rotation3D, rotation);
        zox_sys_i(Omega3D, omega);
        zox_sys_o(Alpha3D, alpha);
        const float body_dt = physics_body_dt(ClockDelta_, i);
        if (!(body_dt > 0)) {
            continue;
        }
        const physics_step step = physics_step_new(zox_has(e, Frictioned) ? omega_dissipation3 : 0, body_dt);
        alpha->value = float3_add(alpha->value, physics3_balance(rotation->value, omega->value,
            physics3_up(gravity->value), step, body_dt, balance_spin_max));
    }
    zox_sys_on_end();
} zoxd_system(balance3_system);
