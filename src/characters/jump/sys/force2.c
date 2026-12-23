#define zox_jump_tiles2 3.3f     // how high a 2D character jumps, its terrain's tiles

// a 2D jump: a kick up against its gravity, at once (no body to crouch first)
//  - its speed after the kick's frame peaks it at its height on any frame rate: v^2 / 2g, and v dt / 2 risen in the frame
void jump2_force_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    init_delta_time();
    zox_sys_begin();
    zox_sys_in(Gravity2D);
    zox_sys_in(Velocity2D);
    zox_sys_out(Acceleration2D);
    zox_sys_out(Jump);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Gravity2D, gravity);
        zox_sys_i(Velocity2D, velocity);
        zox_sys_o(Acceleration2D, acceleration);
        zox_sys_o(Jump, jump);
        if (!jump->value || delta_time <= 0 || gravity->value.y >= 0) {
            continue;
        }
        jump->value = 0;
        const entity terrain = zox_get_link(world, e, TerrainLink);
        const float height = zox_jump_tiles2 * (zox_valid(terrain) && zox_has(terrain, Scale1) ? zox_getv(terrain, Scale1) : 1);
        const float g = -gravity->value.y;
        const float half_frame = (float) delta_time / 2;
        const float speed = g * (sqrtf(half_frame * half_frame + 2 * height / g) - half_frame);
        acceleration->value.y += (speed - velocity->value.y) / delta_time + g;
    }
    zox_sys_on_end();
} zoxd_system(jump2_force_system);
