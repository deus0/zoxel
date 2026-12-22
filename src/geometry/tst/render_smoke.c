// tst: render_smoke, a red geometry cube drawn in the centre of a camera
//  - no game, player, realm or terrain; the same minimal material and render check on every platform
//  - waits for the mesh upload and camera pass, then checks the screenshot has red cube pixels
//  - setup, spawn, drawn and red count are shared with restore_smoke.c in this folder
extern char zox_screenshot_request[256];
byte zox_tst_render_smoke_stage = 0;
entity zox_tst_render_smoke_camera = 0;
entity zox_tst_render_smoke_cube = 0;
uint zox_tst_render_smoke_passes = 0;

// no post processing: its camera draws straight to the screen (a module build has no ui to show a render texture)
void zox_tst_render_smoke_setup() {
    noskybox = 1;
    zox_disable_post_processing = 1;
#ifdef zox_tst_renderer_fixture
    zox_tst_renderer_setup();
#endif
}

// the dark viewport camera looking at the target and the red cube; 1 when the cube couldn't spawn
byte zox_tst_render_smoke_spawn(ecs* world) {
    apply_post_processing_setting(world, main_app, 0);
    const float3 target = { 0, 1000, 0 };
    const float3 eye = float3_add(target, (float3) { 0, 0.25f, 3.0f });
    zox_tst_render_smoke_camera = spawn_viewport_camera(world, main_app, eye, camera_look_at(eye, target), 60,
        viewport_grid_cell(0, 1, 1));
    zox_setv(zox_tst_render_smoke_camera, Color, ((color) { 20, 24, 32, 255 }));
    zox_tst_render_smoke_cube = spawn_cube(world, prefab_cube, target, 0.5f);
    zox_tst_check(zox_tst_render_smoke_cube, "the render smoke cube couldn't spawn");
    if (!zox_tst_render_smoke_cube) {
        return 1;
    }
    zox_setv(zox_tst_render_smoke_cube, Color, ((color) { 220, 40, 40, 255 }));
    nohud = 1;
    const entity game_view = zox_valid(main_cameras[0]) ? zox_get_link(world, main_cameras[0], RenderTextureLink) : 0;
    if (zox_valid(game_view)) {
        zox_add(game_view, Invisible);
    }
    zox_tst_render_smoke_passes = zox_tst_camera_render_passes;
    return 0;
}

// 1 when the cube's mesh is uploaded and settled, and a pass since the spawn has run
byte zox_tst_render_smoke_drawn(ecs* world) {
    const entity camera = zox_tst_render_smoke_camera;
    const entity cube = zox_tst_render_smoke_cube;
    const entity texture = zox_get_link(world, camera, RenderTextureLink);
    const byte direct = !zox_has(camera, RenderCamera) && !zox_valid(texture);
    const byte textured = zox_valid(texture) && zox_getv(texture, TextureGPULink) &&
        !zox_has(texture, RenderTextureDirty) && !zox_has(texture, Initialize) && !zox_has(texture, PreInitialize);
    const guint2 mesh = zox_getv(cube, MeshGPULink);
    zox_tst_progress(zox_tst_camera_render_passes - zox_tst_render_smoke_passes);
    return (direct || textured) && !zox_has(camera, Initialize) && !zox_has(camera, PreInitialize) &&
        !zox_has(cube, Initialize) && !zox_has(cube, PreInitialize) && !zox_has(cube, MeshDirty) &&
        mesh.x && mesh.y && zox_tst_camera_render_passes != zox_tst_render_smoke_passes;
}

// the red cube pixels in the centre of the bmp with this name, -1 when it can't load
int zox_tst_render_smoke_red(const char* name, int2* size) {
    byte* pixels = zox_load_bmp(zox_tst_path(name), size);
    if (!pixels) {
        return -1;
    }
    int red = 0;
    for (int y = size->y * 3 / 8; y < size->y * 5 / 8; y++) {
        for (int x = size->x * 3 / 8; x < size->x * 5 / 8; x++) {
            const byte* p = zox_tst_pixel(pixels, *size, x, y);
            red += p[0] > p[1] + 60 && p[0] > p[2] + 60;
        }
    }
    free(pixels);
    return red;
}

byte zox_tst_render_smoke_ready(ecs* world) {
    if (zox_tst_render_smoke_stage == 0) {
        zox_tst_waiting = "the app and basic 3D shader";
        if (!zox_valid(main_app) || !zox_has(main_app, ShadersReady) || !zox_valid(shader_basic3) ||
            !zox_getv(shader_basic3, ShaderGPULink).x)
        {
            return 0;
        }
        if (zox_tst_render_smoke_spawn(world)) {
            return 1;
        }
        zox_tst_render_smoke_stage = 1;
        return 0;
    }
    if (zox_tst_render_smoke_stage == 1) {
        zox_tst_waiting = "the cube upload and camera pass";
        if (zox_tst_render_smoke_drawn(world)) {
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("render_smoke.bmp"));
            zox_tst_render_smoke_stage = 2;
        }
        return 0;
    }
    zox_tst_waiting = "the render smoke screenshot";
    return !zox_screenshot_request[0];
}

void zox_tst_render_smoke_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_render_smoke_stage == 2, "the cube's camera pass never finished");
    int2 size;
    const int red = zox_tst_render_smoke_red("render_smoke.bmp", &size);
    zox_tst_check(red >= 0, "no render_smoke.bmp screenshot");
    if (red >= 0) {
        zox_log("[tst] render_smoke: [%i] red cube pixels in the centre, view [%ix%i]", red, size.x, size.y);
        zox_tst_check(red > 20, "the cube isn't drawn in the centre ([%i] red pixels)", red);
    }
}
