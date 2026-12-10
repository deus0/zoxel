// tst: camera_downscale, viewport_downscale 4 on a bare app: render cameras draw a quarter of their cell, a screen
//  camera (no RenderCamera) the whole of it, kept through a window resize (viewport_resize_event)
entity zox_tst_downscale_app = 0;
entity zox_tst_downscale_render = 0;
entity zox_tst_downscale_cell = 0;
entity zox_tst_downscale_screen = 0;
byte zox_tst_downscale_viewport_was = 0;

static void zox_tst_downscale_sizes(ecs* world, int2 window, const char* when) {
    const int2 quarter = int2_scale1(window, 0.25f);
    const int2 size = zox_getv(zox_tst_downscale_render, PixelSize);
    zox_tst_check(int2_equals(size, quarter), "%s: render camera [%ix%i] isn't a quarter of the window [%ix%i]",
        when, size.x, size.y, window.x, window.y);
    const int2 screen = zox_getv(zox_tst_downscale_screen, PixelSize);
    zox_tst_check(int2_equals(screen, window), "%s: screen camera [%ix%i] isn't the window [%ix%i]",
        when, screen.x, screen.y, window.x, window.y);
    // its cell's position and size, the size a quarter (zox_tst_camera_in_cell asks camera_viewport_size)
    const float4 cell = viewport_grid_cell(3, 2, 2);
    zox_tst_camera_in_cell(world, zox_tst_downscale_cell, window, cell, when);
    const int2 cell_size = zox_getv(zox_tst_downscale_cell, PixelSize);
    const int2 cell_full = screen_to_canvas_size(window, cell);
    zox_tst_check(int2_equals(cell_size, int2_scale1(cell_full, 0.25f)), "%s: grid cell camera [%ix%i], its cell [%ix%i]",
        when, cell_size.x, cell_size.y, cell_full.x, cell_full.y);
}

void zox_tst_camera_downscale_check(ecs* world) {
    zox_tst_downscale_viewport_was = viewport_downscale;
    viewport_downscale = 4;
    const int2 window = { 1280, 720 };
    const entity app = zox_new();
    zox_add(app, App);
    zox_setv(app, WindowSize, window);
    zox_tst_downscale_app = app;
    zox_tst_downscale_render = spawn_viewport_camera(world, app, float3_zero, quaternion_identity, 60, single_screen_to_canvas);
    zox_tst_downscale_cell = spawn_viewport_camera(world, app, float3_zero, quaternion_identity, 60, viewport_grid_cell(3, 2, 2));
    zox_tst_downscale_screen = spawn_viewport_camera(world, app, float3_zero, quaternion_identity, 60, single_screen_to_canvas);
    zox_remove(zox_tst_downscale_screen, RenderCamera);
    zox_tst_check(zox_has(zox_tst_downscale_render, RenderCamera), "a viewport camera doesn't draw to a texture");
    // the screen camera was spawned a quarter, as a render camera: a resize at the same size gives its full size
    zox_add(app, WindowSizeDirty);
    zox_tst_downscale_sizes(world, window, "spawned");
    const int2 resized = { 800, 400 };
    zox_setv(app, WindowSize, resized);
    zox_add(app, WindowSizeDirty);
    zox_tst_downscale_sizes(world, resized, "resized");
    zox_tst_check(!zox_has(app, WindowSizeDirty), "the resize event stayed on the app");
    zox_delete(zox_tst_downscale_render);
    zox_delete(zox_tst_downscale_cell);
    zox_delete(zox_tst_downscale_screen);
    zox_delete(app);
    viewport_downscale = zox_tst_downscale_viewport_was;
}
