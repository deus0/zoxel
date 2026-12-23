// tst: particle_mesh, particles drawn as meshes (MeshLink), an instanced draw a mesh however many there are
//  - an empty view, then a kind at a time: cubes, quads, points, 2D quads, cubes the world lights: each one draw more a
//    frame (zox_gpu_draws, the frame's before it), none for its other particles
//  - then the view (tst/particle_mesh.bmp): a cube as wide as its size in voxels, its half faded (Alpha) and its twice
//    as bright (Brightness) neighbours by it, a 3D and a 2D quad in their colours
//  - run: bash bsh/tst.sh particle_mesh [--vulkan]
#define zox_tst_pm_each 40
#define zox_tst_pm_kinds 5
#define zox_tst_pm_away 1.5f
#define zox_tst_pm_voxels 16        // its shown cubes' size
static const char* const zox_tst_pm_names[zox_tst_pm_kinds] = { "cubes", "quads", "points", "2D quads", "lit cubes" };
static byte zox_tst_pm_stage = 0;
static uint zox_tst_pm_passes = 0;
static ulong zox_tst_pm_draws = 0;
static int zox_tst_pm_last = 0, zox_tst_pm_same = 0;     // a frame's draws for a camera, frames they stayed so
static int zox_tst_pm_frame_draws[zox_tst_pm_kinds + 1];

static entity zox_tst_pm_spawn(ecs* world, entity prefab, float3 position, color c) {
    const entity e = spawn_particle3_from(world, prefab, position, float3_zero, c);
    zox_setv(e, Gravity3D, float3_zero);
    zox_setv(e, DestroyInTime, 1000);
    return e;
}

static entity zox_tst_pm_spawn2(ecs* world, float2 position, float size) {
    const entity e = zox_ins(world, prefab_particle2_quad);
    zox_setv(e, Position2, position);
    zox_setv(e, Scale1, size);
    zox_setv(e, Color, ((color) { 20, 220, 20, 255 }));
    return e;
}

// behind the camera: drawn, not seen
static void zox_tst_pm_spawn_kind(ecs* world, byte kind) {
    for (int i = 0; i < zox_tst_pm_each; i++) {
        const float3 position = { i * 0.1f, 1000, 10 };
        if (kind == 3) {
            zox_tst_pm_spawn2(world, (float2) { i, 2000 }, 0.1f);
            continue;
        }
        const entity e = zox_tst_pm_spawn(world, kind == 1 ? prefab_particle3_quad : kind == 2 ? prefab_particle3D :
            prefab_particle3_cube, position, color_white);
        if (kind == 4) {
            zox_setv(e, BlockBrightness, 0.5f);
        }
    }
}

static void zox_tst_pm_spawn_view(ecs* world) {
    const color grey = { 180, 180, 180, 255 };
    for (int i = -1; i <= 1; i++) {
        const entity e = zox_tst_pm_spawn(world, prefab_particle3_cube, (float3) { i * 0.45f, 1000, 0 }, grey);
        zox_setv(e, Scale1, zox_tst_pm_voxels);
        if (i < 0) {
            zox_remove(e, FadeOutTime);     // its fade held
            zox_setv(e, Alpha, 0.5f);
        } else if (i > 0) {
            zox_setv(e, Brightness, 2);
        }
    }
    const entity quad = zox_tst_pm_spawn(world, prefab_particle3_quad, (float3) { 0, 999.6f, 0 }, (color) { 20, 20, 220, 255 });
    zox_setv(quad, Scale1, 12);
    zox_tst_pm_spawn2(world, (float2) { 0, 1000.4f }, 0.2f);
}

// no sky or post processing: the view's colours are the shader's
static void zox_tst_particle_mesh_setup() {
    noskybox = 1;
    zox_disable_post_processing = 1;
#ifdef zox_tst_renderer_fixture
    zox_tst_renderer_setup();
#endif
}

static byte zox_tst_particle_mesh_ready(ecs* world) {
    if (!zox_tst_pm_stage) {
        zox_tst_waiting = "the app and its shaders";
        if (!zox_valid(main_app) || !zox_has(main_app, ShadersReady)) {
            return 0;
        }
        apply_post_processing_setting(world, main_app, 0);
        const entity camera = spawn_viewport_camera(world, main_app, (float3) { 0, 1000, zox_tst_pm_away }, quaternion_identity,
            60, viewport_grid_cell(0, 1, 1));
        zox_setv(camera, Color, color_black);
        nohud = 1;
        zox_tst_pm_stage = 1;
        return 0;
    }
    // the full game's menu camera draws them too: a camera's draws, once they stay the same
    const uint passes = zox_tst_camera_render_passes - zox_tst_pm_passes;
    const int draws = passes ? (int) (zox_gpu_draws - zox_tst_pm_draws) / (int) passes : 0;
    zox_tst_pm_passes = zox_tst_camera_render_passes;
    zox_tst_pm_draws = zox_gpu_draws;
    zox_tst_pm_same = passes && draws == zox_tst_pm_last ? zox_tst_pm_same + 1 : 0;
    zox_tst_pm_last = draws;
    zox_tst_progress(zox_tst_pm_stage);
    zox_tst_waiting = "the particles' draws, the same some frames on";
    if (zox_tst_pm_same < 6 || zox_screenshot_request[0]) {
        return 0;
    }
    const byte kind = zox_tst_pm_stage - 1;
    zox_tst_pm_stage++;
    zox_tst_pm_same = 0;
    if (kind <= zox_tst_pm_kinds) {
        zox_tst_pm_frame_draws[kind] = draws;
        if (kind < zox_tst_pm_kinds) {
            zox_tst_pm_spawn_kind(world, kind);
        } else {
            zox_tst_pm_spawn_view(world);
        }
        return 0;
    }
    if (kind == zox_tst_pm_kinds + 1) {
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("particle_mesh.bmp"));
        return 0;
    }
    return 1;
}

static void zox_tst_particle_mesh_check(ecs* world) {
    (void) world;
    for (int i = 0; i < zox_tst_pm_kinds; i++) {
        const int more = zox_tst_pm_frame_draws[i + 1] - zox_tst_pm_frame_draws[i];
        zox_log("[tst] [metric] particle_mesh [%i] %s drew [%i] more", zox_tst_pm_each, zox_tst_pm_names[i], more);
        zox_tst_check(more == 1, "[%i] %s are [%i] draws, not 1", zox_tst_pm_each, zox_tst_pm_names[i], more);
    }
    int2 size;
    byte* pixels = zox_load_bmp(zox_tst_path("particle_mesh.bmp"), &size);
    zox_tst_check(pixels, "the view wasn't saved");
    if (!pixels) {
        return;
    }
    // pixels a metre at the cubes' near sides, and in the middle of each side
    const float side = zox_tst_pm_voxels * vox_model_scale;
    const float metre = size.y / (2 * tanf((float) M_PI / 6)) / (zox_tst_pm_away - side / 2);
    const int y = size.y / 2, middle = size.x / 2, apart = (int) (0.45f * metre);
    int wide = 0, blue = 0, green = 0;
    for (int x = middle - apart / 2; x < middle + apart / 2; x++) {
        wide += zox_tst_pixel(pixels, size, x, y)[0] > 30;
    }
    for (int row = 0; row < size.y; row++) {
        const byte* p = zox_tst_pixel(pixels, size, middle, row);
        blue += p[2] > 150 && p[0] < 80;
        green += p[1] > 150 && p[0] < 80;
    }
    const int faded = zox_tst_pixel(pixels, size, middle - apart, y)[0], solid = zox_tst_pixel(pixels, size, middle, y)[0],
        bright = zox_tst_pixel(pixels, size, middle + apart, y)[0];
    zox_log("[tst] [metric] particle_mesh cube [%i] pixels wide of [%.1f], shades faded [%i] solid [%i] bright [%i], quads [%i] [%i]",
        wide, side * metre, faded, solid, bright, blue, green);
    zox_tst_check(fabsf(wide - side * metre) <= 2, "a [%i] voxel cube is [%i] pixels wide, not [%.1f]", zox_tst_pm_voxels, wide, side * metre);
    zox_tst_check(solid > 40 && abs(faded * 2 - solid) < 12, "half faded, its shade is [%i] of [%i]", faded, solid);
    zox_tst_check(abs(solid * 2 - bright) < 12, "twice as bright, its shade is [%i] of [%i]", bright, solid);
    zox_tst_check(blue > 20 && green > 20, "the 3D quad drew [%i] pixels down its middle, the 2D one [%i]", blue, green);
    free(pixels);
}
