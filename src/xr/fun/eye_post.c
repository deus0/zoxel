// An eye's post processing: the desktop's pass (render_texture_rgb.frag) without its render texture, cheap at a
//  headset's 72 Hz: a triangle over the eye blended on the world it drew, before the 3D uis (eye_render.c)
//  - the vignette (CameraVignette), under water (CameraTint) and its canvas's fade (CanvasOverlay: a pause, a game's
//    end), by view angle so both eyes' match (their views are off centre)
//  - two draws: the world times a colour (the vignette, the water's soak, the fade's dark), then one added (the
//    water's blue, the fade's colour), only when there's one
//  - left out: the blur (a view blurred with the head can't be focused, eye strain), the noise (grain stuck on the
//    lenses); outlines, bloom and the tonemap are eye_target.c's pass (each eye's target), the lids eye_render.c's
guint xr_eye_post_program = 0;

static const char* xr_eye_post_vertex_source =
"uniform vec4 view;\n"      // the eye's view tangents over its height: left, right, its image's bottom, top
"out vec2 at;\n"
"void main() {\n"
"    vec2 corner = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));\n"   // a triangle over the eye
"    at = vec2(mix(view.x, view.y, corner.x), mix(view.z, view.w, corner.y));\n"
"    gl_Position = vec4(corner * 2.0 - 1.0, 0.0, 1.0);\n"
"}\n";

// as render_texture_rgb.frag's: its vignette, the water's soak and blue, then the fade over them
static const char* xr_eye_post_fragment_source =
"uniform vec4 effect;\n"    // x vignette, y under water, z the fade's alpha, w 1: the added draw
"uniform vec4 fade;\n"      // the fade's colour
"in vec2 at;\n"
"out vec4 frag_color;\n"
"void main() {\n"
"    float kept = max(0.0, 1.0 - smoothstep(0.2, 1.0, length(at)) * effect.x) * (1.0 - effect.z);\n"
"    if (effect.w > 0.5) {\n"
"        frag_color = vec4(vec3(0.0, 0.03, 0.07) * effect.y * kept + fade.rgb * effect.z, 0.0);\n"
"    } else {\n"
"        frag_color = vec4(mix(vec3(1.0), vec3(0.6, 0.82, 1.05), effect.y) * kept, 1.0);\n"
"    }\n"
"}\n";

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

// whether there's any (a multiview pass binds each eye's layer for it, eye_render.c): none with the PostProcessing
//  setting off (it was greyed in VR, unsupported, while this pass drew anyway)
byte xr_eye_post_shows(ecs* world) {
    if (zox_disable_post_processing) {
        return 0;
    }
    const entity overlay = xr_eye_fade(world);
    return xr_eye_vignette(world) > 0 || xr_eye_tint(world) > 0 || (overlay && zox_getv(overlay, Alpha) > 0);
}

void xr_eye_post(ecs* world, float4 fov, byte flip_y) {
    if (!xr_eye_post_shows(world)) {
        return;
    }
    const float vignette = xr_eye_vignette(world);
    const float tint = xr_eye_tint(world);
    const entity overlay = xr_eye_fade(world);
    const float fade = overlay ? zox_getv(overlay, Alpha) : 0;
    if (!xr_eye_post_program) {
        xr_eye_post_program = zox_gpu_draw_program(xr_eye_post_vertex_source, xr_eye_post_fragment_source);
    }
    if (!xr_eye_post_program) {
        return;
    }
    const float down = tanf(fov.z), up = tanf(fov.w), height = up - down;
    zox_gpu_disable_depth_test();
    zox_gpu_disable_culling();
    zox_gpu_material(xr_eye_post_program);
    zox_gpu_program_float4(xr_eye_post_program, "view", (float4) { tanf(fov.x) / height, tanf(fov.y) / height,
        (flip_y ? up : down) / height, (flip_y ? down : up) / height });
    zox_gpu_program_float4(xr_eye_post_program, "fade", overlay ? color_to_float4(zox_getv(overlay, FillColor)) : float4_zero);
    for (byte added = 0; added < 2 && (!added || tint > 0 || fade > 0); added++) {
        if (added) {
            zox_gpu_enable_blend_premultiplied();
        } else {
            zox_gpu_enable_blend_multiply();
        }
        zox_gpu_program_float4(xr_eye_post_program, "effect", (float4) { vignette, tint, fade, added });
        zox_gpu_render_triangles(3);
    }
    zox_disable_material();
    zox_gpu_disable_blend();
    zox_gpu_enable_culling();
    zox_gpu_enable_depth_test();
}

// the gpu let go (apps.GpuDispose): made again at its next draw
static void xr_eye_post_dispose_event(iter* it) {
    (void) it;
    if (xr_eye_post_program) {
        zox_gpu_dispose_program(xr_eye_post_program);
    }
    xr_eye_post_program = 0;
}
