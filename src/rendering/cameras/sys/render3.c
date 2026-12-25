#if defined(zox_tests) && defined(zox_opengl) && defined(zox_windows)
static void (*test_camera_depth)(entity, const char*, float4x4, float3, float2, float2);
#endif
#ifdef zox_tests
uint zox_tst_camera_render_passes = 0;
#endif

static inline byte camera_early_order(ecs* world, entity e) {
    return zox_has(e, CameraEarlyOrder) ? zox_getv(e, CameraEarlyOrder) : 0;
}

// a camera as it's drawn now: where from, by which projection (clipped, as in matrix), and its part of what's bound
typedef struct {
    float4x4 matrix;        // its view, then its projection
    float4x4 projection;
    float3 position;
    float2 viewport_position;
    float2 viewport_size;
    color clear;
} camera_view3;

// what a camera sees drawn into what's bound: its part cleared (cameras sharing it keep what the others drew), then
//  every 3D system. A camera for a headset's eyes, once for each (xr/fun/eye_early.c)
void camera_render3_view(ecs* world, entity e, const camera_view3* view) {
    byte dbg_log = 0;
    // pass these data to systems
    renderer_camera = e;
    render_camera_fov = zox_getv(e, FieldOfView);
    render_camera_matrix = view->matrix;
    render_camera_position = view->position;
    renderer_fog_color = zox_getv(e, FogColor);
    render_underwater = zox_has(e, Underwater);
    render_viewport_height = view->viewport_size.y;
    zox_gpu_set_viewport(view->viewport_position, view->viewport_size);
    render_view_upload(world, e, float4x4_depth_from_w(view->projection), view->viewport_position, view->viewport_size);
    zox_gpu_set_clear_color(color_to_float4(view->clear));
    zox_gpu_clear_rect(view->viewport_position, view->viewport_size);
#if defined(zox_tests) && defined(zox_opengl) && defined(zox_windows)
    if (test_camera_depth) {
        test_camera_depth(e, NULL, view->matrix, view->position, view->viewport_position, view->viewport_size);
    }
#endif
    // TODO: Tag systems as Render2D systems and use tag here
    for (byte j = 0; j < max_render_loop_orders; j++) {
        for (size_t k = 0; k < render3D_systems->size; k++) {
            entity system = render3D_systems->data[k];
            if (!zox_valid(system)) {
                zox_loge("Render3D System Invalid [%i]", k);
                continue;
            }
            byte order =
                zox_has(system, RenderOrder) ?
                    zox_getv(system, RenderOrder) :
                    0;
            if (order == j) {
                if (dbg_log >= 2) {
                    zox_log(" - %i [%s] (%i)",
                        k,
                        zox_getn(system),
                        j);
                }
                zox_gpu_run_system(world, system, zox_has(system, RenderParallel));
#if defined(zox_tests) && defined(zox_opengl) && defined(zox_windows)
                if (test_camera_depth) {
                    test_camera_depth(e, zox_getn(system), view->matrix, view->position, view->viewport_position, view->viewport_size);
                }
#endif
            }
        }
    }
}

// a render camera's texture bound to draw to, its outline mask cleared, written by outlined models if outlines are
//  drawn (doc/features/outlines.md). Returns whether there's one
byte camera_render3_bind(guint fbo, byte outlines) {
    if (!fbo || !zox_gpu_bind_fbo(fbo)) {
        return 0;
    }
    render_outlines = outlines && zox_camera_outlines && zox_gpu_outlines_supported();
    if (render_outlines) {
        zox_gpu_clear_outline_mask();
    }
    return 1;
}

// it's drawn: its mips for bloom (vulkan made them as its pass ended)
void camera_render3_unbind(guint fbo) {
    render_outlines = 0;
    zox_gpu_reset_fbo();
    if (zox_camera_bloom()) {
        zox_gpu_fbo_mips(fbo);
    }
}

// draws cameras' 3D: early, the ones of an order the others show the texture of (CameraEarly, CameraEarlyOrder)
// NOTE: NO need to time as it runs systems inside it
static void camera_render3(iter* it, byte early, byte early_order) {
    if (!rendering) {
        return;
    }
    zox_gpu_enable_depth_test();        // cull for 3D things
    zox_gpu_enable_culling();
    zox_gpu_disable_blend();
    zox_sys_world();
    if (zox_hdr_output_begin && !early) {
        zox_hdr_output_begin(world);    // hdr output: the frame into its canvas (graphics/dat/hdr_output.c)
    }
    zox_sys_begin();
    zox_sys_in(ViewProjectionMatrix);
    zox_sys_in(Position3D);
    zox_sys_in(ScreenPosition);
    zox_sys_in(PixelSize);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ViewProjectionMatrix, matrix);
        zox_sys_i(Position3D, position);
        zox_sys_i(ScreenPosition, screen_position);
        zox_sys_i(PixelSize, screen_size);
        if (early && camera_early_order(world, e) != early_order) {
            continue;
        }
        const uint fbo = zox_has(e, RenderCamera) && zox_has(e, FrameBufferLink) ?
            zox_getv(e, FrameBufferLink) :
            0;
        // a render camera draws only into its texture: till it's linked (render_texture_initialize_system), nothing,
        //  not onto the screen (its grey clear and its scene at the bottom left, a frame or two as its ui spawns)
        if (zox_has(e, RenderCamera) && !camera_render3_bind(fbo, 1)) {
            continue;
        }
        const camera_view3 view = {
            .matrix = matrix->value,
            .projection = zox_has(e, CameraClip) ?
                camera_clipped_projection(zox_getv(e, ProjectionMatrix), zox_getv(e, TransformMatrix), zox_getv(e, CameraClip)) :
                zox_getv(e, ProjectionMatrix),
            .position = position->value,
            // rendering to texture: the whole texture, else its part of the screen
            .viewport_position = fbo ? float2_zero : int2_to_float2(screen_position->value),
            .viewport_size = int2_to_float2(screen_size->value),
            .clear = zox_has(e, Color) ? zox_getv(e, Color) : color_black,
        };
        camera_render3_view(world, e, &view);
        if (fbo) {
            camera_render3_unbind(fbo);
        }
#ifdef zox_tests
        zox_tst_camera_render_passes++;
#endif
    }
    render_underwater = 0;
    render_outlines = 0;
}

// the highest order of the early cameras in query, -1 with none
int camera_early_highest(ecs* world, query* query) {
    int highest = -1;
    zox_sys_query_begin();
    while (zox_sys_query_loop()) {
        for (int j = 0; j < it2.count; j++) {
            highest = int_max(highest, camera_early_order(world, it2.entities[j]));
        }
    }
    return highest;
}

// once a frame: the highest order first, each drawn before the ones that show it
void camera_render3_early_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    for (int order = camera_early_highest(world, query); order >= 0; order--) {
        zox_sys_query_begin();
        while (zox_sys_query_loop()) {
            camera_render3(&it2, 1, order);
        }
    }
    zox_sys_on_end();
} zoxd_system(camera_render3_early_system);

void camera_render3_system(iter* it) {
    zox_sys_on_begin();
    camera_render3(it, 0, 0);
    zox_sys_on_end();
} zoxd_system(camera_render3_system);
