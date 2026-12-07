// tst: physics_turn_gravity, turning on a wall applies torque along the character's gravity up, not world y
//  - run: bash bsh/tst.sh physics_turn_gravity --module controllers
static byte zox_tst_physics_turn_gravity_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_physics_turn_gravity_check(ecs* world) {
    (void) world;
    const float3 up = { 1, 0, 0 };
    const float4 rotation = quaternion_from_to(float3_up, up);
    const float3 forward = float4_rotate_float3(rotation, (float3) { 0, 0, 1 });
    const float3 face = float4_rotate_float3(quaternion_from_axis_angle(up, 45 * degrees_to_radians), forward);
    Alpha3D alpha = { 0 };
    const double old_delta = zox_delta_time;
    zox_delta_time = 1.0 / 60.0;
    character3_turn(rotation, &alpha, float3_zero, face, up);
    zox_delta_time = old_delta;
    const float3 world_alpha = physics3_body_to_world(rotation, alpha.value);
    const float3 off_up = float3_cross(world_alpha, up);
    zox_log("[tst] physics_turn_gravity torque [%.4f %.4f %.4f], off up [%.4f]",
        world_alpha.x, world_alpha.y, world_alpha.z, float3_length(off_up));
    zox_tst_check(float3_length(off_up) < 0.0001f,
        "wall turning torque leaves gravity up by [%.4f]", float3_length(off_up));
    zox_tst_check(float3_dot(world_alpha, up) > 0, "a positive 45-degree turn doesn't turn along its gravity up");
}
