// tst: ui3_layers, nested 3D layers stay separate near and far, without a game or terrain
static entity zox_tst_ul_camera, zox_tst_ul_canvas, zox_tst_ul_outer, zox_tst_ul_inner;
static uint zox_tst_ul_passes;
static byte zox_tst_ul_stage;
static int zox_tst_ul_near_red = -1, zox_tst_ul_near_blue = -1, zox_tst_ul_far_red = -1, zox_tst_ul_far_blue = -1;

static void zox_tst_ul_setup(void) {
    noskybox = 1;
    zox_disable_post_processing = 1;
#if defined(zox_module_universe) && defined(zox_sdl)
    zox_tst_ui_screen_setup();
#endif
}

static byte zox_tst_ul_uploaded(ecs* world) {
    const entity frames[2] = { zox_tst_ul_outer, zox_tst_ul_inner };
    for (byte i = 0; i < 2; i++) {
        const guint2 mesh = zox_getv(frames[i], MeshGPULink);
        if (!zox_valid(frames[i]) || zox_has(frames[i], Initialize) || zox_has(frames[i], PreInitialize) ||
            zox_has(frames[i], MeshDirty) || !mesh.x || !mesh.y || !zox_getv(frames[i], MeshRenderCount) ||
            !zox_getv(frames[i], TextureGPULink))
        {
            return 0;
        }
    }
    const float3 at = zox_getv(zox_tst_ul_canvas, Position3D);
    const float4x4 transform = zox_getv(zox_tst_ul_canvas, TransformMatrix);
    return fabsf(transform.w.x - at.x) < 0.0001f && fabsf(transform.w.y - at.y) < 0.0001f &&
        fabsf(transform.w.z - at.z) < 0.0001f && zox_tst_camera_render_passes >= zox_tst_ul_passes + 4;
}

static int zox_tst_ul_pixels(const char* name, byte channel) {
    int2 size = int2_zero;
    byte* pixels = zox_load_bmp(zox_tst_path(name), &size);
    int count = 0;
    if (pixels) {
        for (int i = 0; i < size.x * size.y; i++) {
            const byte* p = pixels + i * 3;
            count += p[channel] > 220 && p[(channel + 1) % 3] < 40 && p[(channel + 2) % 3] < 40;
        }
    }
    free(pixels);
    return count;
}

static byte zox_tst_ul_ready(ecs* world) {
    zox_tst_progress(zox_tst_ul_stage);
    fog_density = 0;
    if (zox_tst_ul_stage == 0) {
        if (!zox_valid(main_app)) {
            return 0;
        }
        apply_post_processing_setting(world, main_app, 0);
        const float3 eye = { 0, 0, 3 };
        zox_tst_ul_camera = spawn_viewport_camera(world, main_app, eye, camera_look_at(eye, float3_zero), 60,
            viewport_grid_cell(0, 1, 1));
        zox_setv(zox_tst_ul_camera, Color, ((color) { 20, 24, 32, 255 }));
        zox_tst_ul_canvas = spawn_canvas3(world, prefab_canvas3, float3_zero, 1, int2_single(64));
        zox_tst_ul_outer = spawn_element3(world, prefab_frame3, zox_tst_ul_canvas, float2_centre, int2_zero, int2_single(64));
        zox_setv(zox_tst_ul_outer, FillColor, ((color) { 255, 0, 0, 255 }));
        zox_setv(zox_tst_ul_outer, OutlineColor, ((color) { 255, 0, 0, 255 }));
        zox_setv(zox_tst_ul_outer, Layer, 2);
        zox_tst_ul_inner = spawn_element3(world, prefab_frame3, zox_tst_ul_canvas, float2_centre, int2_zero, int2_single(32));
        zox_setv(zox_tst_ul_inner, FillColor, ((color) { 0, 0, 255, 255 }));
        zox_setv(zox_tst_ul_inner, OutlineColor, ((color) { 0, 0, 255, 255 }));
        zox_setv(zox_tst_ul_inner, Layer, 3);
        nohud = 1;
        zox_tst_ul_passes = zox_tst_camera_render_passes;
        zox_tst_ul_stage = 1;
        return 0;
    }
    if (zox_tst_ul_stage == 1 || zox_tst_ul_stage == 3) {
        zox_tst_waiting = zox_tst_ul_stage == 1 ? "near layers uploaded and drawn" : "far layers transformed and drawn";
        if (!zox_tst_ul_uploaded(world) || !zox_tst_ui_drawn(world)) {
            return 0;
        }
        zox_tst_ui_capture(zox_tst_ul_stage == 1 ? "ui3_layers_near.bmp" : "ui3_layers_far.bmp");
        zox_tst_ul_stage++;
        return 0;
    }
    if (zox_screenshot_request[0]) {
        return 0;
    }
    if (zox_tst_ul_stage == 2) {
        zox_tst_ul_near_red = zox_tst_ul_pixels("ui3_layers_near.bmp", 0);
        zox_tst_ul_near_blue = zox_tst_ul_pixels("ui3_layers_near.bmp", 2);
        zox_setv(zox_tst_ul_canvas, Position3D, ((float3) { 0, 0, -20 }));
        zox_tst_ul_passes = zox_tst_camera_render_passes;
        zox_tst_ul_stage = 3;
        return 0;
    }
    zox_tst_ul_far_red = zox_tst_ul_pixels("ui3_layers_far.bmp", 0);
    zox_tst_ul_far_blue = zox_tst_ul_pixels("ui3_layers_far.bmp", 2);
    return 1;
}

static void zox_tst_ul_check(ecs* world) {
    (void) world;
    zox_log("[tst] ui3_layers: near red [%i] blue [%i], far red [%i] blue [%i]",
        zox_tst_ul_near_red, zox_tst_ul_near_blue, zox_tst_ul_far_red, zox_tst_ul_far_blue);
    zox_tst_check(zox_tst_ul_near_red > 200, "the near outer layer isn't visible");
    zox_tst_check(zox_tst_ul_near_blue > 0 && zox_tst_ul_near_blue * 6 > zox_tst_ul_near_red,
        "near layers fight: blue [%i] red [%i]", zox_tst_ul_near_blue, zox_tst_ul_near_red);
    zox_tst_check(zox_tst_ul_far_red > 0, "the far outer layer isn't visible");
    zox_tst_check(zox_tst_ul_far_blue > 0 && zox_tst_ul_far_blue * 6 > zox_tst_ul_far_red,
        "far layers fight: blue [%i] red [%i]", zox_tst_ul_far_blue, zox_tst_ul_far_red);
    zox_delete(zox_tst_ul_canvas);
    zox_delete(zox_tst_ul_camera);
}
