// An eye's post processing: the desktop's pass (render_texture_rgb.frag) without its render texture, cheap at a
//  headset's 72 Hz: a triangle over the eye blended on the world it drew, before the 3D uis (eye_render.c)
//  - the vignette (CameraVignette), under water (CameraTint) and its canvas's fade (CanvasOverlay: a pause, a game's
//    end), by view angle so both eyes' match (their views are off centre)
//  - two draws: the world times a colour (the vignette, the water's soak, the fade's dark), then one added (the
//    water's blue, the fade's colour), only when there's one
//  - left out: the blur (a view blurred with the head can't be focused, eye strain), the noise (grain stuck on the
//    lenses); outlines, bloom and the tonemap are eye_target.c's pass (each eye's target), the lids eye_render.c's
//  - its shader res/shaders/xr/eye_overlay (with multiview both eyes in one draw), made with the xr camera
entity xr_eye_post_material = 0;

// the first player's canvas fade (its CanvasOverlay), 0 none
static inline entity xr_eye_fade(ecs* world) {
    const entity canvas = zox_valid(zox_players[0]) ? zox_get_link(world, zox_players[0], CanvasLink) : 0;
    const entity e = zox_valid(canvas) ? zox_get_child_by_id(world, canvas, zox_id(CanvasOverlay)) : 0;
    return zox_valid(e) && !zox_getv(e, Invisible) ? e : 0;
}

static inline float xr_eye_vignette(ecs* world) {
    return zox_vignette && zox_valid(xr_camera) && zox_has(xr_camera, CameraVignette) ? zox_getv(xr_camera, CameraVignette) : 0;
}

static inline float xr_eye_tint(ecs* world) {
    return zox_valid(xr_camera) && zox_has(xr_camera, CameraTint) ? zox_getv(xr_camera, CameraTint) : 0;
}

// whether there's any (a multiview pass draws both eyes' in one draw, eye_render.c): none with the PostProcessing
//  setting off (it was greyed in VR, unsupported, while this pass drew anyway)
byte xr_eye_post_shows(ecs* world) {
    if (zox_disable_post_processing) {
        return 0;
    }
    const entity overlay = xr_eye_fade(world);
    return xr_eye_vignette(world) > 0 || xr_eye_tint(world) > 0 || (overlay && zox_getv(overlay, Alpha) > 0);
}

// an eye's view tangents over its height (the vertex shader's views)
static inline float4 xr_eye_post_view(float4 fov, byte flip_y) {
    const float down = tanf(fov.z), up = tanf(fov.w), height = up - down;
    return (float4) { tanf(fov.x) / height, tanf(fov.y) / height, (flip_y ? up : down) / height, (flip_y ? down : up) / height };
}

void xr_eye_post_spawn(ecs* world) {
    if (!zox_valid(xr_eye_post_material)) {
        xr_eye_post_material = spawn_material_request(world, "material_eye_overlay", "eye_overlay.vert", "eye_overlay.frag");
    }
}

// the eyes' (count, fovs) into what's bound: multiview's both in one draw, else the one
void xr_eye_post(ecs* world, const float4* fovs, byte count, byte flip_y) {
    if (!xr_eye_post_shows(world)) {
        return;
    }
    const guint program = zox_valid(xr_eye_post_material) ? zox_getv(xr_eye_post_material, MaterialGPULink) : 0;
    if (!program) {
        return;
    }
    const float vignette = xr_eye_vignette(world);
    const float tint = xr_eye_tint(world);
    const entity overlay = xr_eye_fade(world);
    const float fade = overlay ? zox_getv(overlay, Alpha) : 0;
    zox_gpu_disable_depth_test();
    zox_gpu_disable_culling();
    zox_gpu_material(program);
    const float4 views[2] = { xr_eye_post_view(fovs[0], flip_y), xr_eye_post_view(fovs[count - 1], flip_y) };
    zox_gpu_float4_array(zox_gpu_get_material_property(program, "views"), views, 2);
    zox_gpu_float4(zox_gpu_get_material_property(program, "fade"), overlay ? color_to_float4(zox_getv(overlay, FillColor)) : float4_zero);
    for (byte added = 0; added < 2 && (!added || tint > 0 || fade > 0); added++) {
        if (added) {
            zox_gpu_enable_blend_premultiplied();
        } else {
            zox_gpu_enable_blend_multiply();
        }
        zox_gpu_float4(zox_gpu_get_material_property(program, "effect"), (float4) { vignette, tint, fade, added });
        zox_gpu_render_triangles(3);
    }
    zox_disable_material();
    zox_gpu_disable_blend();
    zox_gpu_enable_culling();
    zox_gpu_enable_depth_test();
}
