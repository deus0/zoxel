// tst: ui3_cube_lines, cube debug lines respect a 3D overlay's depth even when their pass runs after it
//  - a red canvas at the origin, a terrain target's corner-anchored green BoundsDebugger behind it, then in front
//  - no game, realm, generated terrain, skybox or post processing; only a viewport camera and the two fixtures
extern byte noskybox;
extern byte zox_disable_post_processing;
extern uint zox_tst_camera_render_passes;
extern uint cube_line_drawn;
static entity zox_tst_ucl_camera, zox_tst_ucl_canvas, zox_tst_ucl_frame, zox_tst_ucl_cube, zox_tst_ucl_target;
static byte zox_tst_ucl_stage;
static uint zox_tst_ucl_passes, zox_tst_ucl_draws;

static void zox_tst_ucl_setup(void) {
    noskybox = 1;
    zox_disable_post_processing = 1;
}

static byte zox_tst_ucl_uploaded(ecs* world) {
    const entity camera = zox_tst_ucl_camera;
    const entity frame = zox_tst_ucl_frame;
    const entity texture = zox_get_link(world, camera, RenderTextureLink);
    const byte direct = !zox_has(camera, RenderCamera) && !zox_valid(texture);
    const byte textured = zox_valid(texture) && zox_getv(texture, TextureGPULink) &&
        !zox_has(texture, RenderTextureDirty) && !zox_has(texture, Initialize) && !zox_has(texture, PreInitialize);
    const guint2 mesh = zox_getv(frame, MeshGPULink);
    return (direct || textured) && !zox_has(camera, Initialize) && !zox_has(camera, PreInitialize) &&
        !zox_has(frame, Initialize) && !zox_has(frame, PreInitialize) && !zox_has(frame, MeshDirty) &&
        mesh.x && mesh.y && zox_getv(frame, MeshRenderCount) && zox_getv(frame, TextureGPULink) &&
        zox_tst_camera_render_passes >= zox_tst_ucl_passes + 4;
}

static byte zox_tst_ucl_ready(ecs* world) {
    zox_tst_progress(zox_tst_ucl_stage);
    fog_density = 0;
    if (zox_tst_ucl_stage == 0) {
        zox_tst_waiting = "the app, camera and 3D line material";
        if (!zox_valid(main_app) || !zox_valid(main_cameras[0]) || !zox_valid(material_line3D) ||
            !zox_getv(material_line3D, MaterialGPULink))
        {
            return 0;
        }
        apply_post_processing_setting(world, main_app, 0);
        const float3 target = float3_zero;
        const float3 eye = { 0, 0, 3 };
        zox_tst_ucl_camera = spawn_viewport_camera(world, main_app, eye, camera_look_at(eye, target), 60,
            viewport_grid_cell(0, 1, 1));
        zox_setv(zox_tst_ucl_camera, Color, ((color) { 20, 24, 32, 255 }));
        zox_tst_ucl_canvas = spawn_canvas3(world, prefab_canvas3, target, 1, int2_single(64));
        zox_tst_ucl_frame = spawn_element3(world, prefab_frame3, zox_tst_ucl_canvas, float2_centre, int2_zero,
            int2_single(64));
        zox_setv(zox_tst_ucl_frame, FillColor, ((color) { 255, 0, 0, 255 }));
        zox_setv(zox_tst_ucl_frame, OutlineColor, ((color) { 255, 0, 0, 255 }));
        zox_tst_ucl_target = zox_new();
        zox_setv(zox_tst_ucl_target, Position3D, ((float3) { -0.6f, -0.6f, -1.05f }));
        zox_setv(zox_tst_ucl_target, Bounds3D, ((float3) { 0.6f, 0.6f, 0.05f }));
        zox_tst_ucl_cube = spawn_bounds_debugger(world, zox_tst_ucl_target, zox_getv(zox_tst_ucl_target, Bounds3D), 1, 1);
        zox_setv(zox_tst_ucl_cube, LineThickness, 4);
        zox_setv(zox_tst_ucl_cube, Color, ((color) { 0, 255, 0, 255 }));
        zox_remove(zox_tst_ucl_cube, RenderDepth);   // keep the fixture green, not a render-depth colour
        // Deliberately draw lines last: the behind case then proves depth, not just registration order.
        zox_set(zox_id(cube_line_render_system), RenderOrder, { 3 });
        nohud = 1;
        const entity game_view = zox_get_link(world, main_cameras[0], RenderTextureLink);
        if (zox_valid(game_view)) {
            zox_setv(game_view, RenderDisabled, 1);
        }
        zox_tst_ucl_passes = zox_tst_camera_render_passes;
        zox_tst_ucl_draws = cube_line_drawn;
        zox_tst_ucl_stage = 1;
        return 0;
    }
    if (zox_tst_ucl_stage == 1 || zox_tst_ucl_stage == 3) {
        zox_tst_waiting = zox_tst_ucl_stage == 1 ? "the overlay over lines behind it" : "the lines in front";
        if (!zox_tst_ucl_uploaded(world)) {
            return 0;
        }
        zox_tst_ui_capture(zox_tst_ucl_stage == 1 ? "ui3_cube_lines_behind.ppm" : "ui3_cube_lines_front.ppm");
        zox_tst_ucl_stage++;
        return 0;
    }
    if (zox_screenshot_request[0]) {
        return 0;
    }
    if (zox_tst_ucl_stage == 2) {
        zox_setv(zox_tst_ucl_target, Position3D, ((float3) { -0.6f, -0.6f, 0.95f }));
        zox_tst_ucl_passes = zox_tst_camera_render_passes;
        zox_tst_ucl_stage = 3;
        return 0;
    }
    return 1;
}

static void zox_tst_ucl_counts(const char* name, int* red, int* green) {
    int2 size = int2_zero;
    byte* pixels = zox_tst_load_ppm(zox_tst_path(name), &size);
    *red = *green = 0;
    if (pixels) {
        for (int y = 0; y < size.y; y++) {
            for (int x = 0; x < size.x; x++) {
                const byte* p = zox_tst_ppm_pixel(pixels, size, x, y);
                *red += p[0] > p[1] + 60 && p[0] > p[2] + 60;
                *green += p[1] > p[0] + 60 && p[1] > p[2] + 60;
            }
        }
    }
    free(pixels);
}

static void zox_tst_ucl_check(ecs* world) {
    (void) world;
    int behind_red, behind_green, front_red, front_green;
    zox_tst_ucl_counts("ui3_cube_lines_behind.ppm", &behind_red, &behind_green);
    zox_tst_ucl_counts("ui3_cube_lines_front.ppm", &front_red, &front_green);
    zox_log("[tst] ui3_cube_lines: behind red [%i] green [%i], front red [%i] green [%i]",
        behind_red, behind_green, front_red, front_green);
    zox_tst_check(cube_line_drawn > zox_tst_ucl_draws, "the cube line renderer never accepted the fixture");
    zox_tst_check(behind_red > 20, "the red overlay isn't visible behind the fixture");
    zox_tst_check(!behind_green, "[%i] green line pixels drew through the overlay", behind_green);
    zox_tst_check(front_green > 0, "the antithesis drew no green lines in front of the overlay");
    zox_delete(zox_tst_ucl_cube);
    zox_delete(zox_tst_ucl_target);
    zox_delete(zox_tst_ucl_canvas);
    zox_delete(zox_tst_ucl_camera);
}
