// tst: physics_turn_steps, the turn's spin maths on local values, no world: the face turns 0.064 rad a step around
//  up for 10 steps at dt 1/60, then holds; the body lags behind at first, then settles on it, its spin stopped
//  - run: bash bsh/tst.sh physics_turn_steps --module controllers
static byte zox_tst_physics_turn_steps_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_physics_turn_steps_check(ecs* world) {
    (void) world;
    const float3 up = float3_up;
    const float dt = 1.0f / 60.0f;
    float4 rotation = quaternion_from_axis_angle(up, 0);
    float3 omega = float3_zero;
    float turned = 0, turned_first = 0, turned_ten = 0;
    const double old_delta = zox_delta_time;
    zox_delta_time = 1.0 / 60.0;
    for (int i = 0; i < 180; i++) {
        // the face: 0.064 rad a step around up for 10 steps, then it holds
        const float face_angle = 0.064f * float_min((float) (i + 1), 10);
        const float3 face = float4_rotate_float3(quaternion_from_axis_angle(up, face_angle), (float3) { 0, 0, 1 });
        Alpha3D alpha = { 0 };
        character3_turn(rotation, &alpha, omega, face, up);
        omega = float3_add(omega, float3_scale(alpha.value, dt)); // alpha times the step on the spin
        const float3 turn = float3_scale(omega, dt);              // the rotation turns by the spin
        const float angle = float3_length(turn);
        if (angle > 0) {
            // physics3_turn's quaternion calls, turning the rotation by the spin
            quaternion_rotate_quaternion_p(&rotation, quaternion_from_axis_angle(float3_scale(turn, 1.0f / angle), angle));
            const float length = sqrtf(rotation.x * rotation.x + rotation.y * rotation.y + rotation.z * rotation.z + rotation.w * rotation.w);
            const float inv = 1.0f / length;
            rotation = (float4) { rotation.x * inv, rotation.y * inv, rotation.z * inv, rotation.w * inv };
        }
        turned += float3_dot(turn, up);     // back counts against it
        if (i == 0) {
            turned_first = angle;
        }
        if (i == 9) {
            turned_ten = turned;
        }
    }
    zox_delta_time = old_delta;
    const float spin = float3_length(omega);
    zox_log("[tst] physics_turn_steps first %.4f, at 10 %.4f, final %.4f, spin %.4f",
        turned_first, turned_ten, turned, spin);
    zox_tst_check(turned_first < 0.8f * 0.064f,
        "the first step turned [%.4f] of [%.4f]", turned_first, 0.8f * 0.064f);
    zox_tst_check(turned_ten > 0.5f * 0.64f,
        "after 10 steps turned [%.4f] of [%.4f]", turned_ten, 0.5f * 0.64f);
    zox_tst_check(fabsf(turned - 0.64f) < 0.02f,
        "settled [%.4f] from [0.64]", turned);
    zox_tst_check(spin < 0.05f, "the spin settled at [%.4f]", spin);
}
