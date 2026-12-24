// tst: maths_quad3, a rectangle's facing on any surface (quaternion_from_normal_up), and the way from one to another
//  - in at the front comes out at the other's front, moving away from it; there and back is where it began
//  - a crossing counts only from the front, inside the edges
//  - an eye behind one sees through it what's in front of it, between its sides (quad3_window_planes)
//  - run: bash bsh/tst.sh maths_quad3
void zox_tst_maths_quad3_check(ecs* world) {
    (void) world;
    const float epsilon = 0.001f;
    const float3 normals[] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 0, 1 }, { 0, 0, -1 }, { 0, 1, 0 }, { 0, -1, 0 },
        { 0.6f, 0, 0.8f }, { 0, 0.6f, -0.8f } };
    const int count = sizeof(normals) / sizeof(normals[0]);
    for (int i = 0; i < count; i++) {
        const float3 up = fabsf(normals[i].y) > 0.9f ? (float3) { 0, 0, -1 } : (float3) { 0, 1, 0 };
        const quad3 in = { { 3, 4, -5 }, quaternion_from_normal_up(normals[i], up), { 0.5f, 1 } };
        const float3 z = quad3_normal(&in), y = float4_rotate_float3(in.rotation, (float3) { 0, 1, 0 });
        zox_tst_check(zox_tst_maths_error3(z, normals[i]) < epsilon, "normal [%i] faces [%f %f %f]", i, z.x, z.y, z.z);
        const float3 level = float3_normalize(float3_sub(up, float3_scale(z, float3_dot(up, z))));
        zox_tst_check(zox_tst_maths_error3(y, level) < epsilon, "normal [%i] up is [%f %f %f], expected [%f %f %f]",
            i, y.x, y.y, y.z, level.x, level.y, level.z);
        const float3 ahead = quad3_world(&in, (float3) { 0.2f, 0.3f, 2 });
        const float4 plane4 = quad3_plane(&in);
        zox_tst_check(fabsf(float3_dot(float4_xyz(plane4), ahead) + plane4.w - 2) < epsilon, "[%i]'s plane isn't 2 behind a point 2 ahead", i);
        for (int j = 0; j < count; j++) {
            const quad3 out = { { -20, 7, 11 }, quaternion_from_normal_up(normals[j], (float3) { 0, 1, 0.01f }), { 0.5f, 1 } };
            const float3 seen = quad3_local(&out, quad3_carry(&in, &out, ahead));
            zox_tst_check(zox_tst_maths_error3(seen, (float3) { -0.2f, 0.3f, -2 }) < epsilon,
                "[%i] to [%i]: a point in front came out at [%f %f %f]", i, j, seen.x, seen.y, seen.z);
            zox_tst_check(zox_tst_maths_error3(float4x4_multiply_float3(quad3_carry_matrix(&in, &out), ahead), quad3_carry(&in, &out, ahead)) < epsilon * 9,
                "[%i] to [%i]: its matrix puts the point elsewhere", i, j);
            zox_tst_check(zox_tst_maths_error3(float4_rotate_float3(quad3_turn(&in, &out), float3_scale(z, -9)),
                float3_scale(quad3_normal(&out), 9)) < epsilon * 9, "[%i] to [%i]: straight in didn't come straight out", i, j);
            zox_tst_check(zox_tst_maths_error3(quad3_carry(&out, &in, quad3_carry(&in, &out, ahead)), ahead) < epsilon * 9,
                "[%i] to [%i]: there and back isn't where it began", i, j);
        }
    }
    // stood up: level, looking where it did across the ground; from straight up or down, its top says which way
    const float3 up = { 0, 1, 0 }, front = { 0, 0, 1 }, side = { 1, 0, 0 };
    for (int i = 0; i < 24; i++) {
        const float yaw = i * 0.7f, pitch = -1.5f + i * 0.125f;
        const float3 level = float4_rotate_float3(quaternion_from_axis_angle(up, yaw), front);
        const float4 turned = quaternion_rotate(quaternion_from_axis_angle(up, yaw), quaternion_from_axis_angle(side, pitch));
        const float4 stood = quaternion_stand(turned, up, front);
        zox_tst_check(zox_tst_maths_error3(float4_rotate_float3(stood, up), up) < epsilon, "stood up at pitch [%f] it isn't upright", pitch);
        zox_tst_check(zox_tst_maths_error3(float4_rotate_float3(stood, front), level) < epsilon, "stood up at pitch [%f] it turned", pitch);
    }
    const quad3 q = { { 0, 0, 0 }, quaternion_identity, { 0.5f, 1 } };
    zox_tst_check(fabsf(quad3_distance(&q, (float3) { 0.2f, 0.9f, -2 }) - 2) < epsilon, "a point over it isn't its height away");
    zox_tst_check(fabsf(quad3_distance(&q, (float3) { 3.5f, 5, 0 }) - 5) < epsilon, "a point past its corner isn't as far as the corner is");
    zox_tst_check(fabsf(quad3_crossing(&q, (float3) { 0, 0, 1 }, (float3) { 0, 0, -3 }) - 0.25f) < epsilon, "a way straight in doesn't cross a quarter along");
    zox_tst_check(quad3_crossing(&q, (float3) { 0, 0, -1 }, (float3) { 0, 0, 1 }) < 0, "it's crossed from behind");
    const quad3 off = { { 6, 3.3f, 1.9f }, quaternion_from_normal_up((float3) { -1, 0, 0 }, (float3) { 0, 1, 0 }), { 0.25f, 0.5f } };
    const quad3 on = quad3_snap(&off, 0.5f);
    zox_tst_check(zox_tst_maths_error3(on.position, (float3) { 6, 3.5f, 1.75f }) < epsilon, "onto a grid it moved to [%f %f %f]", on.position.x, on.position.y, on.position.z);
    plane window[6];
    quad3_window_planes(&q, (float3) { 0, 0, -1 }, window);     // half a metre more to each side a metre in front
    zox_tst_check(is_sphere_in_frustum(window, (float3) { 0.9f, 0, 1 }, 0), "through a window it doesn't see what's in it");
    zox_tst_check(!is_sphere_in_frustum(window, (float3) { 1.1f, 0, 1 }, 0), "through a window it sees past its side");
    zox_tst_check(!is_sphere_in_frustum(window, (float3) { 0, -2.1f, 1 }, 0), "through a window it sees under it");
    zox_tst_check(!is_sphere_in_frustum(window, (float3) { 0, 0, -0.5f }, 0), "through a window it sees what's behind it");
    zox_tst_check(is_sphere_in_frustum(window, (float3) { 1.1f, 0, 1 }, 0.2f), "through a window it doesn't see what's half in it");
    zox_tst_check(quad3_crossing(&q, (float3) { 0.6f, 0, 1 }, (float3) { 0.6f, 0, -1 }) < 0, "it's crossed past its side");
    zox_tst_check(quad3_crossing(&q, (float3) { 0, 0, 2 }, (float3) { 0, 0, 1 }) < 0, "it's crossed before it's reached");
}
