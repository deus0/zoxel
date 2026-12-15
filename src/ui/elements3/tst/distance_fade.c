// tst: ui3_distance_fade, a canvas3's DistanceFade by the camera drawing it: whole within x metres, gone past y,
//  between them faded by distance (name labels whole to 8 metres, gone by 12, current.md)
//  - a canvas at the origin fading from 8 to 12, the drawing camera at 4, 10 and 13 metres: 1, 0.5 and 0
//  - a canvas without one stays whole

static byte zox_tst_ui3_distance_fade_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_ui3_distance_fade_check(ecs* world) {
    const entity canvas = zox_new();
    zox_setv(canvas, Position3D, float3_zero);
    zox_setv(canvas, DistanceFade, ((float2) { 8, 12 }));
    const entity plain = zox_new();
    zox_setv(plain, Position3D, float3_zero);
    const entity camera = zox_new();
    const entity drawing = renderer_camera;
    renderer_camera = camera;
    const float distances[] = { 4, 10, 13 };
    const float expected[] = { 1, 0.5f, 0 };
    for (int i = 0; i < 3; i++) {
        zox_setv(camera, Position3D, ((float3) { 0, 0, distances[i] }));
        const float alpha = canvas3_alpha(world, canvas);
        zox_tst_check(fabsf(alpha - expected[i]) < 0.001f, "at [%.0f] metres its alpha is [%.3f], not [%.3f]",
            distances[i], alpha, expected[i]);
    }
    zox_tst_check(canvas3_alpha(world, plain) == 1, "a canvas without a fade faded [%.3f]", canvas3_alpha(world, plain));
    renderer_camera = drawing;
    zox_delete(canvas);
    zox_delete(plain);
    zox_delete(camera);
}
