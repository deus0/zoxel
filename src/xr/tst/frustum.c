// tst: xr_frustum, each eye's view edges inside the culling frustum: fixed eye and body transforms through the same
//  culling and frustum code, no game or player (its game soak, xr_frustum_world: gam/zoxel/tst/xr)
//  - run: bash bsh/tst.sh xr_frustum

// how far p is outside the planes (0 inside), as is_sphere_in_frustum measures
static inline float zox_tst_xr_frustum_outside(const plane* planes, float3 p) {
    float worst = 0;
    for (int i = 0; i < zox_camera_planes; i++) {
        const float d = float3_dot(planes[i].normal, p) - planes[i].distance;
        worst = float_max(worst, -d);
    }
    return worst;
}

int zox_tst_xrf_checked = 0;
float zox_tst_xrf_worst = 0;

byte zox_tst_xr_frustum_ready(ecs* world) {
    (void) world;
    const float3 turns[] = { { 0, 0, 0 }, { -0.5f, 1.2f, 0 }, { 0.6f, -2.0f, 0.3f }, { 0, 3.0f, -0.2f } };
    const float aspects[] = { 0.75f, 1, 1.4f };
    const float distances[] = { 1, 8, 40 };
    const float4x4 body = float4x4_transform((float3) { 3, 2, -4 },
        quaternion_from_euler((float3) { 0.1f, 0.4f, -0.1f }));
    for (int a = 0; a < 3; a++) {
        const float4 eye_fovs[2] = { xr_sim_eye_fov(0, aspects[a]), xr_sim_eye_fov(1, aspects[a]) };
        const float4 cull_fov = xr_cull_angles(eye_fovs[0], eye_fovs[1]);
        const float4x4 projection = camera_projection_from_angles(cull_fov, camera_near_distance, camera_far_distance);
        for (int t = 0; t < 4; t++) {
            const float4 head_rotation = quaternion_from_euler(turns[t]);
            const float4x4 head = float4x4_transform(xr_sim_head_place(head_rotation), head_rotation);
            const float4x4 camera = float4x4_multiply(head, body);
            const float4x4 view = float4x4_inverse(camera);
            const float4x4 vp = float4x4_multiply(view, projection);
            double3 corners[8];
            plane planes[zox_camera_planes];
            calculate_frustum_corners_d3(vp, corners);
            frustum_to_planes_d3(corners, planes);
            for (byte i = 0; i < 2; i++) {
                const float4x4 eye = float4x4_multiply(xr_sim_eye_matrix(i, head_rotation), body);
                const float4 fov = eye_fovs[i];
                for (int k = 0; k < 3; k++) {
                    const float d = distances[k];
                    for (int c = 0; c < 4; c++) {
                        const float x = tanf(c % 2 ? fov.y : fov.x) * d;
                        const float y = tanf(c / 2 ? fov.w : fov.z) * d;
                        const float4 p = float4x4_multiply_float4(eye, (float4) { x, y, -d, 1 });
                        const float outside = zox_tst_xr_frustum_outside(planes, (float3) { p.x, p.y, p.z }) / d;
                        zox_tst_xrf_worst = float_max(zox_tst_xrf_worst, outside);
                        zox_tst_xrf_checked++;
                    }
                }
            }
        }
    }
    return 1;
}

void zox_tst_xr_frustum_check(ecs* world) {
    (void) world;
    zox_log("[tst] xr_frustum: [%i] fixed eye corners, worst [%.4f] of distance outside", zox_tst_xrf_checked,
        zox_tst_xrf_worst);
    zox_tst_check(zox_tst_xrf_checked == 288, "checked [%i/288] fixed eye corners", zox_tst_xrf_checked);
    zox_tst_check(zox_tst_xrf_worst < 0.01f, "an eye sees [%.3f] of its distance past the culling frustum",
        zox_tst_xrf_worst);
}

void zox_tsts_xr_frustum(ecs* world) {
    zox_tst_add("xr_frustum", zox_tst_xr_frustum_ready, zox_tst_xr_frustum_check, 30);
    zox_tst_set_setup("xr_frustum", NULL, 1);
}
