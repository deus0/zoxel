// what a player's devices ask of its 2D character: a direction, no longer than 1, and running
static float2 player2_wants(ecs* world, entity player, byte* running) {
    const entity action = get_input_action(world, player, zox_id(ActionMove));
    float2 wants = action ? zox_getv(action, ZeviceStick) : float2_zero;
    wants.x = -wants.x;     // the move's x points left (controllers3/sys/movement.c)
    if (float_abs(wants.x) <= joystick_cutoff_buffer) {
        wants.x = 0;
    }
    if (float_abs(wants.y) <= joystick_cutoff_buffer) {
        wants.y = 0;
    }
    const float length = sqrtf(wants.x * wants.x + wants.y * wants.y);
    *running = devices_get_pressed(get_input_button(world, player, zox_id(ActionRun)));
    return length > 1 ? (float2) { wants.x / length, wants.y / length } : wants;
}

// a player walks its 2D character by forces (doc/modules/physics.md)
//  - from above: pushed every way against its drag, topping out at its speed
//  - with gravity (a platformer's): pushed along the ground toward its speed, or to a stop, less in the air; its jump let
//    go early is cut short
void controller2_move_system(iter* it) {
    zox_sys_on_begin();
    init_delta_time();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        const entity character = zox_get_link(world, e, CharacterLink);
        if (state->value != zox_player_state_playing || delta_time <= 0 || !zox_valid(character) ||
            !zox_has(character, Character2D) || zox_has(character, DisableMovement)) {
            continue;
        }
        byte running;
        const float2 wants = player2_wants(world, e, &running);
        const entity terrain = zox_get_link(world, character, TerrainLink);
        const float tile = zox_valid(terrain) && zox_has(terrain, Scale1) ? zox_getv(terrain, Scale1) : 1;
        const float speed = walk_tiles2 * tile * (running ? run_speed2 : 1);
        const float2 velocity = zox_getv(character, Velocity2D);
        Acceleration2D* acceleration = zox_getm(character, Acceleration2D);
        if (!zox_has(character, Gravity2D)) {
            acceleration->value.x += wants.x * speed * friction2D;
            acceleration->value.y += wants.y * speed * friction2D;
            continue;
        }
        const float grip = zox_getv(character, Grounded) ? ground_grip2 : air_grip2;
        acceleration->value.x += (wants.x * speed - velocity.x) * float_min(grip, 1 / (float) delta_time);
        // a touch button's tap isn't held: its jump is whole
        if (velocity.y > 0 && zox_getv(e, DeviceMode) != zox_device_mode_touchscreen && !devices_get_pressed(get_input_button(world, e, zox_id(ActionJump)))) {
            acceleration->value.y += zox_getv(character, Gravity2D).y * jump_cut2;
        }
    }
    zox_sys_on_end();
} zoxd_system(controller2_move_system);
