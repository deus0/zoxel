// An eye's target (doc/features/vr.md Post processing): while Camera Outlines, Bloom, Tonemap or HDR is on, each eye
//  draws into a texture of its own, then one pass (res/shaders/xr/eye_pass.vert and the desktop's
//  render_texture_rgb.frag) draws it into the eye's image with its outlines, bloom and tonemap
//  - each eye's: a colour (half floats with mips for bloom, while hdr: zox_camera_hdr), a depth and an outline mask
//    (the rbo's), made while one's on, freed when none is
//  - the whole eye drawn into it (the world, eye_post.c, the lids, the 3D uis), y up (its image flipped by the pass)
//  - multiview (doc/plans/multiview.md): the eyes drawn into an offscreen 2 layer target (no eye targets), then one
//    multiview pass (xr/eye_pass.frag) reads each eye's layer into its image (gl's and vulkan's
//    zox_gpu_views_offscreen)
//  - the pass leaves out the desktop's blur, vignette, tint and lids (eye_post.c's, the lids eye_render.c's) and its
//    grain (stuck on the lenses)
typedef struct {
    guint fbo;
    guint texture;
    guint rbo;
    int2 size;
    byte hdr;
    byte mips;
} xr_eye_target;

xr_eye_target xr_eye_targets[2];
entity xr_eye_pass_material = 0;
uint xr_views_post_drawn = 0;  // both eyes' post processing in one pass, counted (the headset's fps log)
#ifdef zox_multiview_offscreen
zox_gpu_views_offscreen xr_eye_views;       // both eyes drawn in one pass
zox_gpu_views_offscreen xr_eye_views_ref;   // multiview's reference: each eye drawn alone, copied into its layer
int2 xr_eye_views_size;
#endif

static inline guint xr_eye_pass_program(ecs* world) {
    return zox_valid(xr_eye_pass_material) ? zox_getv(xr_eye_pass_material, MaterialGPULink) : 0;
}

// whether the eyes draw into targets: a setting needing one on (with PostProcessing), its pass ready
byte xr_eye_targets_wanted(ecs* world) {
    const byte outlines = zox_camera_outlines && zox_gpu_outlines_supported();
    return !zox_disable_post_processing && (outlines || zox_camera_hdr()) && xr_eye_pass_program(world);
}

static void xr_eye_target_free(xr_eye_target* target) {
    if (target->fbo) {
        zox_gpu_dispose_fbo(target->fbo);
        zox_gpu_dispose_rbo(target->rbo);
        zox_gpu_dispose_texture(target->texture);
    }
    *target = (xr_eye_target) { 0 };
}

void xr_eye_targets_free() {
    for (byte i = 0; i < 2; i++) {
        xr_eye_target_free(&xr_eye_targets[i]);
    }
#ifdef zox_multiview_offscreen
    zox_gpu_views_offscreen_dispose(&xr_eye_views);
    zox_gpu_views_offscreen_dispose(&xr_eye_views_ref);
    xr_eye_views_size = int2_zero;
#endif
}

// made (again for another size or format)
static void xr_eye_target_make(xr_eye_target* target, int2 size) {
    const byte hdr = zox_camera_hdr(), mips = zox_camera_bloom();
    if (target->fbo && int2_equals(target->size, size) && target->hdr == hdr && target->mips == mips) {
        return;
    }
    xr_eye_target_free(target);
    *target = (xr_eye_target) { .size = size, .hdr = hdr, .mips = mips };
    target->texture = spawn_gpu_texture_buffer();
    set_render_texture_gpu(target->texture, size, 1);
    target->rbo = zox_gpu_create_rbo();
    zox_gpu_set_rbo_size(target->rbo, size);
    target->fbo = zox_gpu_create_fbo();
    zox_gpu_link_fbo_rbo(target->fbo, target->rbo);
    zox_gpu_fbo_to_texture(target->fbo, target->texture);
}

// each frame before the eyes draw: made while wanted, freed when not; returns whether they're drawn into
//  - force: made with no post processing (each eye alone as multiview's reference, on a runtime that can't draw an
//    eye's layer alone: gl's eyes drawn into their targets, its pass then a copy)
byte xr_eye_targets_update(ecs* world, const xr_eye_view eyes[2], byte force) {
    if (!(force ? xr_eye_pass_program(world) != 0 : xr_eye_targets_wanted(world))) {
        xr_eye_targets_free();
        return 0;
    }
#ifdef zox_multiview_offscreen
    // the eyes' 2 layer arrays, made as they're drawn
    if (zox_gpu_multiview) {
        xr_eye_views_size = float2_to_int2(eyes[0].viewport_size);
        return 1;
    }
#endif
    for (byte i = 0; i < 2; i++) {
        xr_eye_target_make(&xr_eye_targets[i], float2_to_int2(eyes[i].viewport_size));
    }
    return 1;
}

// the target's drawing begun: its outline mask cleared, outlined models write it
static void xr_eye_target_begin() {
    render_outlines = zox_camera_outlines && zox_gpu_outlines_supported();
    if (render_outlines) {
        zox_gpu_clear_outline_mask();
    }
}

// its mips made for bloom (after it's drawn)
static inline void xr_eye_target_mips(byte i) {
    if (xr_eye_targets[i].mips) {
        zox_gpu_fbo_mips(xr_eye_targets[i].fbo);
    }
}

#ifdef zox_multiview_offscreen
// gl multiview's programs draw 2 views: the eyes into the offscreen 2 layer target, both in one pass; one eye alone
//  (only 0 or 1, the reference) drawn into both its layers, its first then copied into the reference's layer
static void xr_eye_targets_draw_views(ecs* world, const xr_eye_view eyes[2], float4x4 body, byte only) {
    const byte hdr = zox_camera_hdr(), mips = zox_camera_bloom();
    zox_gpu_views_offscreen_bind(&xr_eye_views, xr_eye_views_size, hdr, mips);
    xr_eye_target_begin();
    if (only < 2) {
        xr_render_eye(world, eyes[only].matrix, eyes[only].fov, body, float2_zero, int2_to_float2(xr_eye_views_size), 0);
    } else {
        xr_render_views(world, eyes, body, 0);
    }
    render_outlines = 0;
    if (only < 2) {
        zox_gpu_views_offscreen_make(&xr_eye_views_ref, xr_eye_views_size, hdr, mips);
        zox_gpu_views_offscreen_copy_layer(&xr_eye_views, 0, &xr_eye_views_ref, only);
        zox_gpu_views_offscreen_mips(&xr_eye_views_ref);
    } else {
        zox_gpu_views_offscreen_mips(&xr_eye_views);
    }
}

// both eyes' post processing in one multiview pass (eye_pass.frag): each eye's layer of the views (ref: each drawn
//  alone) into its layer of what's bound (the headset's image, the simulator's)
void xr_eye_views_pass(ecs* world, const xr_eye_view eyes[2], byte flip_y, byte ref) {
    const guint program = xr_eye_pass_program(world);
    const zox_gpu_views_offscreen* views = ref ? &xr_eye_views_ref : &xr_eye_views;
    if (!program || !views->color) {
        return;
    }
    zox_gpu_set_viewport(eyes[0].viewport_position, eyes[0].viewport_size);
    zox_gpu_disable_depth_test();
    zox_gpu_disable_culling();
    zox_gpu_disable_blend();
    zox_gpu_material(program);
    // vulkan's render textures aren't flipped as its frame's images are (vulkan/fun/state.c): drawn flipped
    zox_gpu_float(zox_gpu_get_material_property(program, "flip_y"), flip_y != (render_backend == zox_render_backend_vulkan));
    zox_gpu_float(zox_gpu_get_material_property(program, "brightness"), 1);
    zox_gpu_float(zox_gpu_get_material_property(program, "alpha"), 1);
    zox_gpu_float(zox_gpu_get_material_property(program, "noiseless"), 1);
    zox_gpu_int(zox_gpu_get_material_property(program, "zexture"), 0);
    render_texture_tonemap(program);
    const gint bloom = zox_gpu_get_material_property(program, "bloom");
    if (bloom >= 0) {
        zox_gpu_float(bloom, views->mips ? zox_bloom_strength : 0);
    }
    // outlines: the left eye's projection (the eyes' near, far and focal match to a pixel)
    const gint data = zox_gpu_get_material_property(program, "outline_data");
    if (data >= 0) {
        zox_gpu_int(zox_gpu_get_material_property(program, "depth_texture"), 1);
        zox_gpu_int(zox_gpu_get_material_property(program, "mask_texture"), 2);
        const float4x4 projection = camera_projection_from_angles(eyes[0].fov, xr_near_distance, xr_far_distance);
        const byte on = zox_camera_outlines && zox_gpu_outlines_supported();
        const float plane_near = projection.w.z / (projection.z.z - 1);
        const float plane_far = projection.w.z / (projection.z.z + 1);
        const float focal = xr_eye_views_size.y * projection.y.y * 0.5f;
        zox_gpu_float4(data, on ? (float4) { 1, plane_near, plane_far, zox_outline_width * focal } : float4_zero);
    }
    zox_gpu_views_offscreen_read(views);
    zox_gpu_render_triangles(3);
    zox_gpu_views_offscreen_read(NULL);
    zox_disable_material();
    zox_gpu_enable_culling();
    zox_gpu_enable_depth_test();
    xr_views_post_drawn++;
}
#endif

// an eye drawn into its target (unflipped, at its whole size)
void xr_eye_target_draw(ecs* world, byte i, const xr_eye_view eyes[2], float4x4 body) {
#ifdef zox_multiview_offscreen
    if (zox_gpu_multiview) {
        xr_eye_targets_draw_views(world, eyes, body, i);
        return;
    }
#endif
    const xr_eye_target* target = &xr_eye_targets[i];
    if (!zox_gpu_bind_fbo(target->fbo)) {
        return;
    }
    xr_eye_target_begin();
    xr_render_eye(world, eyes[i].matrix, eyes[i].fov, body, float2_zero, int2_to_float2(target->size), 0);
    render_outlines = 0;
    zox_gpu_reset_fbo();
    xr_eye_target_mips(i);
}

// both eyes into their targets (multiview): gl's in one pass, vulkan's each alone
void xr_eye_targets_draw(ecs* world, const xr_eye_view eyes[2], float4x4 body) {
#ifdef zox_multiview_offscreen
    xr_eye_target_draw(world, 2, eyes, body);
#else
    for (byte i = 0; i < 2; i++) {
        xr_eye_target_draw(world, i, eyes, body);
    }
#endif
}

// the eye's target drawn into what's bound (its image, or its half of the window) with its outlines, bloom and tonemap
void xr_eye_target_pass(ecs* world, byte i, const xr_eye_view* eye, byte flip_y) {
    const guint program = xr_eye_pass_program(world);
    const xr_eye_target* target = &xr_eye_targets[i];
    if (!program || !target->fbo) {
        return;
    }
    zox_gpu_set_viewport(eye->viewport_position, eye->viewport_size);
    zox_gpu_disable_depth_test();
    zox_gpu_disable_culling();
    zox_gpu_disable_blend();
    zox_gpu_material(program);
    // vulkan's render textures aren't flipped as its frame's images are (vulkan/fun/state.c): the target's drawn flipped
    const byte flip = flip_y != (render_backend == zox_render_backend_vulkan);
    zox_gpu_float(zox_gpu_get_material_property(program, "flip_y"), flip);
    zox_gpu_float(zox_gpu_get_material_property(program, "brightness"), 1);
    zox_gpu_float(zox_gpu_get_material_property(program, "alpha"), 1);
    zox_gpu_float(zox_gpu_get_material_property(program, "noiseless"), 1);
    zox_gpu_bind_texture(target->texture);
    zox_gpu_int(zox_gpu_get_material_property(program, "zexture"), 0);
    render_texture_tonemap(program);
    const gint bloom = zox_gpu_get_material_property(program, "bloom");
    if (bloom >= 0) {
        zox_gpu_float(bloom, target->mips ? zox_bloom_strength : 0);
    }
    // its projection unflipped (as its target's drawn): the pixels a world unit spans at a depth of 1, near and far
    const float4x4 projection = camera_projection_from_angles(eye->fov, xr_near_distance, xr_far_distance);
    const byte bound = post_outlines_bind(program, target->rbo, target->size.y * projection.y.y * 0.5f, projection);
    zox_gpu_render_triangles(3);
    if (bound) {
        zox_gpu_bind_texture_unit(1, 0);
        zox_gpu_bind_texture_unit(2, 0);
    }
    zox_gpu_reset_texture();
    zox_disable_material();
    zox_gpu_enable_culling();
    zox_gpu_enable_depth_test();
}

// the pass' material (the desktop's post shader, its own vertex shader), made with the xr camera
void xr_eye_pass_spawn(ecs* world) {
    if (!zox_valid(xr_eye_pass_material)) {
        xr_eye_pass_material = spawn_material_request(world, "material_eye_pass", "eye_pass.vert", "eye_pass.frag");
    }
    xr_eye_post_spawn(world);   // the eyes' overlays' (eye_post.c)
}

// the gpu let go (apps.GpuDispose): made again at the next frame wanting them
static void xr_eye_targets_dispose_event(iter* it) {
    (void) it;
    xr_eye_targets_free();
}
