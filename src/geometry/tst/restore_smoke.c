// tst: restore_smoke_cube, a red geometry cube still draws after the gpu's resources are disposed and restored
//  - the render_smoke fixture for the cube, then opengl_dispose_resources and opengl_restore_resources mid test
//  - checks both screenshots (before the dispose and after the restore) have red cube pixels
extern char zox_screenshot_request[256];
byte zox_tst_restore_smoke_stage = 0;
uint zox_tst_restore_smoke_calls = 0;
double zox_tst_restore_smoke_ms = 0;

byte zox_tst_restore_smoke_ready(ecs* world) {
    if (zox_tst_restore_smoke_stage == 0) {
        zox_tst_waiting = "the app and basic 3D shader";
        if (!zox_valid(main_app) || !zox_has(main_app, ShadersReady) || !zox_valid(shader_basic3) ||
            !zox_getv(shader_basic3, ShaderGPULink).x)
        {
            return 0;
        }
        if (zox_tst_render_smoke_spawn(world)) {
            return 1;
        }
        zox_tst_restore_smoke_stage = 1;
        return 0;
    }
    if (zox_tst_restore_smoke_stage == 1) {
        zox_tst_waiting = "the cube upload and camera pass";
        if (zox_tst_render_smoke_drawn(world)) {
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("restore_smoke_a.bmp"));
            zox_tst_restore_smoke_stage = 2;
        }
        return 0;
    }
    if (zox_tst_restore_smoke_stage == 2) {
        zox_tst_waiting = "the restore smoke a screenshot";
        if (!zox_screenshot_request[0]) {
            opengl_dispose_resources(world);
            zox_tst_restore_smoke_stage = 3;
        }
        return 0;
    }
    if (zox_tst_restore_smoke_stage == 3) {
        zox_tst_waiting = "three calls before the restore";
        if (++zox_tst_restore_smoke_calls >= 3) {
            zox_tst_restore_smoke_ms = get_time_ms();
            opengl_restore_resources(world);
            zox_tst_render_smoke_passes = zox_tst_camera_render_passes;
            zox_tst_restore_smoke_stage = 4;
        }
        return 0;
    }
    if (zox_tst_restore_smoke_stage == 4) {
        zox_tst_waiting = "the cube upload and camera pass after the restore";
        if (zox_tst_render_smoke_drawn(world)) {
            zox_tst_restore_smoke_ms = get_time_ms() - zox_tst_restore_smoke_ms;
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("restore_smoke_b.bmp"));
            zox_tst_restore_smoke_stage = 5;
        }
        return 0;
    }
    zox_tst_waiting = "the restore smoke b screenshot";
    return !zox_screenshot_request[0];
}

void zox_tst_restore_smoke_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_restore_smoke_stage == 5, "the cube's camera pass never finished");
    for (int i = 0; i < 2; i++) {
        const char* name = i ? "restore_smoke_b.bmp" : "restore_smoke_a.bmp";
        int2 size;
        const int red = zox_tst_render_smoke_red(name, &size);
        zox_tst_check(red >= 0, "no %s screenshot", name);
        if (red >= 0) {
            zox_log("[tst] restore_smoke_cube: [%i] red cube pixels in %s, view [%ix%i]", red, name, size.x, size.y);
            zox_tst_check(red > 20, "the cube isn't drawn %s the restore ([%i] red pixels)", i ? "after" : "before", red);
        }
    }
    zox_log("[tst] restore_smoke_cube: [%.3f] ms from the restore to the second screenshot", zox_tst_restore_smoke_ms);
}
