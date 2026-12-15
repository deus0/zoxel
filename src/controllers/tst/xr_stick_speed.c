// tst: xr_stick_speed, a headset's stick walks the view's way at the body's speed that way (xr_stick_move): its
//  forward speed along the body, its side speed across it (current.md: the body walks slower sideways)
//  - side speed 2, forward 4; the stick pushed ahead
//  - the body facing the view: 4 ahead (as before)
//  - the body turned 90 degrees off the view: 2, still the view's way
//  - the body turned 45 degrees: between them (sqrt(10): half each way, squared), the view's way

static byte zox_tst_xr_stick_speed_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_xr_stick_speed_check(ecs* world) {
    (void) world;
    const float2 top = { 2, 4 };
    const float3 ahead = { 0, 0, 1 };
    const float4 view = float4_identity;
    const float angles[] = { 0, (float) M_PI / 2, (float) M_PI / 4 };
    const float expected[] = { 4, 2, sqrtf(10) };
    for (int i = 0; i < 3; i++) {
        const float4 body = quaternion_from_axis_angle(float3_up, angles[i]);
        const float3 move = xr_stick_move(body, view, ahead, top);
        zox_tst_check(fabsf(float3_length(move) - expected[i]) < 0.01f, "body turned [%.2f]: speed [%.3f], not [%.3f]",
            angles[i], float3_length(move), expected[i]);
        zox_tst_check(fabsf(move.x) < 0.001f && move.z > 0, "body turned [%.2f]: walked [%.2f %.2f], not the view's way",
            angles[i], move.x, move.z);
    }
}
