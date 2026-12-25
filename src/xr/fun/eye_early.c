// What the eyes see in a texture (a portal's view: CameraEarly with a CameraCarry), drawn before them: a picture for each
//  eye, side by side (camera_eye_viewport), from where that eye is now carried through (CameraCarry)
//  - the deepest first (CameraEarlyOrder), an eye's in an eye's: a portal in a portal shows the same eye its own
//  - the world alone: no lids, no overlays, nor the player's own uis (the eye they're drawn over has them)
//  - gl's multiview programs only draw both views at once, into a 2 layer target: none are drawn there, a portal its
//    colour. Vulkan's draw one as well
static byte xr_early_can_draw() {
#ifdef zox_multiview_gl
    return !zox_gpu_multiview;
#else
    return 1;
#endif
}

static void xr_early_eye(ecs* world, entity e, const xr_eye_view* eye, float4x4 body, byte index) {
    const float4x4 transform = float4x4_multiply(float4x4_multiply(xr_eye_scaled(eye->matrix), body), zox_getv(e, CameraCarry));
    const float4x4 whole = xr_eye_projection(eye->fov, 0);
    // what it's drawn with is what's read off it (portal_picture_taken)
    zox_setm(e, TransformMatrix, transform);
    zox_setm(e, ProjectionMatrix, whole);
    const float4x4 projection = camera_clipped_projection(whole, transform, zox_getv(e, CameraClip));
    const float4 viewport = camera_eye_viewport(zox_getv(e, PixelSize), index);
    const camera_view3 view = {
        .matrix = float4x4_multiply(float4x4_inverse(transform), projection),
        .projection = projection,
        .position = float4x4_get_position(transform),
        .viewport_position = { viewport.x, viewport.y },
        .viewport_size = { viewport.z, viewport.w },
        .clear = xr_clear_color,
    };
    render_eye = index;
    camera_render3_view(world, e, &view);
    render_eye = 0;
}

void xr_early_draw(ecs* world, query* query, const xr_eye_view eyes[2], float4x4 body) {
    if (!xr_early_can_draw() || xr_eye_closure(world) >= 1) {
        return;
    }
    zox_gpu_enable_depth_test();
    zox_gpu_enable_culling();
    zox_gpu_disable_blend();
    canvas3_pass = 1;
    for (int order = camera_early_highest(world, query); order >= 0; order--) {
        zox_sys_query_begin();
        while (zox_sys_query_loop()) {
            for (int j = 0; j < it2.count; j++) {
                const entity e = it2.entities[j];
                const guint fbo = zox_getv(e, FrameBufferLink);
                if (camera_early_order(world, e) != order || !camera_render3_bind(fbo, !zox_disable_post_processing)) {
                    continue;
                }
                for (byte i = 0; i < 2; i++) {
                    xr_early_eye(world, e, &eyes[i], body, i);
                }
                camera_render3_unbind(fbo);
#ifdef zox_tests
                zox_tst_camera_render_passes++;
#endif
            }
        }
    }
    canvas3_pass = 0;
    renderer_camera = 0;
    render_underwater = 0;
}
