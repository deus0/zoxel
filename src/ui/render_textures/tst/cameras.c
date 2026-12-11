// Viewport cameras create their screen textures, resize with the app window, and release both when deleted.
#define zox_tst_viewports 4
entity zox_tst_viewport_cameras[zox_tst_viewports];
entity zox_tst_viewport_textures[zox_tst_viewports];
byte zox_tst_viewport_stage = 0;
int zox_tst_viewport_frames = 0;
int2 zox_tst_viewport_window = { 0, 0 };
uint zox_tst_viewport_links_before = 0;
const int2 zox_tst_viewport_resized = { 801, 603 };

void zox_tst_viewport_check_sizes(ecs* world, int2 window, const char* label) {
    for (int i = 0; i < zox_tst_viewports; i++) {
        const entity camera = zox_tst_viewport_cameras[i];
        const float4 cell = viewport_grid_cell(i, 2, 2);
        const int2 size = zox_getv(camera, PixelSize);
        const int2 position = zox_getv(camera, ScreenPosition);
        const int2 expected_size = screen_to_canvas_size(window, cell);
        const int2 expected_position = screen_to_canvas_position(window, cell);
        zox_tst_check(int2_equals(size, expected_size), "%s: viewport [%i] size [%ix%i], expected [%ix%i]",
            label, i, size.x, size.y, expected_size.x, expected_size.y);
        zox_tst_check(int2_equals(position, expected_position), "%s: viewport [%i] at [%ix%i], expected [%ix%i]",
            label, i, position.x, position.y, expected_position.x, expected_position.y);
        const float4x4 projection = zox_getv(camera, ProjectionMatrix);
        const float aspect = expected_size.y ? expected_size.x / (float) expected_size.y : 0;
        const float projected_aspect = projection.x.x ? projection.y.y / projection.x.x : 0;
        zox_tst_check(fabsf(projected_aspect - aspect) < zox_tst_camera_epsilon,
            "%s: viewport [%i] projection aspect [%f], its size's [%f]", label, i, projected_aspect, aspect);
    }
}

// whether every viewport camera is its cell of window, its projection's aspect its size's, and its far distance in its
//  matrix (camera 0's is 10, the rest the default: a point 20 ahead seen by all but camera 0), as the checks want
byte zox_tst_viewport_settled(ecs* world, int2 window, byte far_set) {
    for (int i = 0; i < zox_tst_viewports; i++) {
        const entity camera = zox_tst_viewport_cameras[i];
        if (!zox_valid(camera) || !zox_has(camera, RenderCamera) || !zox_valid(zox_get_link(world, camera, RenderTextureLink))) {
            return 0;
        }
        const float4 cell = viewport_grid_cell(i, 2, 2);
        const int2 expected_size = screen_to_canvas_size(window, cell);
        if (!int2_equals(zox_getv(camera, PixelSize), expected_size) ||
            !int2_equals(zox_getv(camera, ScreenPosition), screen_to_canvas_position(window, cell))) {
            return 0;
        }
        const float4x4 projection = zox_getv(camera, ProjectionMatrix);
        const float aspect = expected_size.y ? expected_size.x / (float) expected_size.y : 0;
        if (!projection.x.x || fabsf(projection.y.y / projection.x.x - aspect) >= zox_tst_camera_epsilon) {
            return 0;
        }
        const float4x4 view_projection = zox_getv(camera, ViewProjectionMatrix);
        const float4 seen = camera_project_point(view_projection, (float3) { 0, 0, 0 });
        if (seen.w <= 0 || fabsf(seen.x) + fabsf(seen.y) >= zox_tst_camera_epsilon) {
            return 0;
        }
        if (far_set) {
            const float4 ahead = camera_project_point(view_projection, (float3) { 0, 0, 4 + i - 20 });
            if ((ahead.w > 0 && ahead.z > -1 && ahead.z < 1) != (i != 0)) {
                return 0;
            }
        }
    }
    return 1;
}

byte zox_tst_camera_viewport_spawn_ready(ecs* world) {
    if (!zox_valid(main_app) || !zox_has(main_app, WindowSize)) {
        main_app = zox_new();
        zox_add(main_app, App);
        zox_set(main_app, WindowSize, { 800, 400 });
    }
    const entity app = main_app;
    zox_tst_viewport_frames++;
    zox_tst_progress(zox_tst_viewport_stage * 1000 + zox_tst_viewport_frames);
    if (zox_tst_viewport_stage == 0) {
        zox_tst_waiting = "the main menu";
        if (zox_tst_viewport_frames < 10) {
            return 0;
        }
        zox_tst_viewport_window = zox_getv(app, WindowSize);
        while (zox_get_link_index(world, app, ViewportCamera, zox_tst_viewport_links_before)) {
            zox_tst_viewport_links_before++;
        }
        for (int i = 0; i < zox_tst_viewports; i++) {
            zox_tst_viewport_cameras[i] = spawn_viewport_camera(world, app, (float3) { 0, 0, 4 + i }, quaternion_identity,
                60, viewport_grid_cell(i, 2, 2));
        }
        zox_tst_viewport_stage = 1;
        zox_tst_viewport_frames = 0;
        return 0;
    }
    if (zox_tst_viewport_stage == 1) {
        // their textures, cells and matrices, or a 60 frame cap for the checks to say which aren't
        zox_tst_waiting = "the viewport cameras' matrices";
        if (!zox_tst_viewport_settled(world, zox_tst_viewport_window, 0) && zox_tst_viewport_frames < 60) {
            return 0;
        }
        for (int i = 0; i < zox_tst_viewports; i++) {
            const entity camera = zox_tst_viewport_cameras[i];
            zox_tst_check(zox_valid(camera), "viewport camera [%i] wasn't spawned", i);
            if (!zox_valid(camera)) {
                return 1;
            }
            zox_tst_check(zox_is_linked(world, app, ViewportCamera, camera), "viewport camera [%i] isn't linked to the app", i);
            zox_tst_check(zox_has(camera, RenderCamera) && zox_valid(zox_get_link(world, camera, RenderTextureLink)),
                "viewport camera [%i] has no screen texture", i);
            zox_tst_check(zox_has(camera, Camera3) && zox_has(camera, Perspective), "viewport camera [%i] isn't a 3D perspective camera", i);
            const float4 seen = camera_project_point(zox_getv(camera, ViewProjectionMatrix), (float3) { 0, 0, 0 });
            zox_tst_check(seen.w > 0 && fabsf(seen.x) + fabsf(seen.y) < zox_tst_camera_epsilon,
                "viewport camera [%i] sees the point ahead at [%f %f] w [%f]", i, seen.x, seen.y, seen.w);
            const float far_distance = zox_getv(camera, CameraFarDistance);
            zox_tst_check(far_distance == camera_far_distance, "viewport camera [%i] far distance [%f], the default is [%f]", i,
                far_distance, camera_far_distance);
        }
        zox_tst_viewport_check_sizes(world, zox_tst_viewport_window, "spawned");
        zox_setv(zox_tst_viewport_cameras[0], CameraFarDistance, 10);
        zox_set(app, WindowSize, { zox_tst_viewport_resized });
        zox_add(app, WindowSizeDirty);
        zox_tst_viewport_stage = 2;
        zox_tst_viewport_frames = 0;
        return 0;
    }
    if (zox_tst_viewport_stage == 2) {
        zox_tst_waiting = "the viewports to resize";
        if (!zox_tst_viewport_settled(world, zox_tst_viewport_resized, 1) && zox_tst_viewport_frames < 60) {
            return 0;
        }
        zox_tst_viewport_check_sizes(world, zox_tst_viewport_resized, "resized");
        for (int i = 0; i < zox_tst_viewports; i++) {
            const float3 ahead = { 0, 0, 4 + i - 20 };
            const float4 seen = camera_project_point(zox_getv(zox_tst_viewport_cameras[i], ViewProjectionMatrix), ahead);
            const byte in_range = seen.w > 0 && seen.z > -1 && seen.z < 1;
            zox_tst_check(in_range == (i != 0), "viewport camera [%i] (far [%.0f]) %s a point 20 ahead (depth [%f])",
                i, zox_getv(zox_tst_viewport_cameras[i], CameraFarDistance), in_range ? "sees" : "doesn't see", seen.z);
        }
        const entity game_camera = main_cameras[0];
        if (zox_valid(game_camera) && zox_has(game_camera, RenderCamera)) {
            const int2 game_size = zox_getv(game_camera, PixelSize);
            const int2 expected = scale_viewport(zox_tst_viewport_resized);
            zox_tst_check(int2_equals(game_size, expected), "game camera resized to [%ix%i], expected [%ix%i]",
                game_size.x, game_size.y, expected.x, expected.y);
        }
        zox_set(app, WindowSize, { zox_tst_viewport_window });
        zox_add(app, WindowSizeDirty);
        for (int i = 0; i < zox_tst_viewports; i++) {
            zox_tst_viewport_textures[i] = zox_get_link(world, zox_tst_viewport_cameras[i], RenderTextureLink);
            zox_delete(zox_tst_viewport_cameras[i]);
        }
        zox_tst_viewport_stage = 3;
        zox_tst_viewport_frames = 0;
        return 0;
    }
    // the cameras, their textures and links gone, or a 60 frame cap for the checks to say what's left
    zox_tst_waiting = "the viewport cameras to be deleted";
    byte gone = 1;
    for (int i = 0; i < zox_tst_viewports; i++) {
        gone &= !zox_valid(zox_tst_viewport_cameras[i]) &&
            !(zox_tst_viewport_textures[i] && zox_valid(zox_tst_viewport_textures[i]));
    }
    gone &= !zox_get_link_index(world, app, ViewportCamera, zox_tst_viewport_links_before);
    return gone || zox_tst_viewport_frames >= 60;
}

void zox_tst_camera_viewport_spawn_check(ecs* world) {
    const entity app = main_app;
    int deleted = 0;
    for (int i = 0; i < zox_tst_viewports; i++) {
        deleted += !zox_valid(zox_tst_viewport_cameras[i]);
    }
    zox_tst_check(deleted == zox_tst_viewports, "only [%i] of [%i] viewport cameras were deleted", deleted, zox_tst_viewports);
    int textures_left = 0;
    for (int i = 0; i < zox_tst_viewports; i++) {
        textures_left += zox_tst_viewport_textures[i] && zox_valid(zox_tst_viewport_textures[i]);
    }
    zox_tst_check(!textures_left, "[%i] viewport cameras' screen textures outlived them", textures_left);
    uint links = 0;
    while (zox_get_link_index(world, app, ViewportCamera, links)) {
        const entity camera = zox_get_link_index(world, app, ViewportCamera, links);
        for (int i = 0; i < zox_tst_viewports; i++) {
            zox_tst_check(camera != zox_tst_viewport_cameras[i], "the app still links deleted viewport camera [%i]", i);
        }
        links++;
    }
    zox_tst_check(links == zox_tst_viewport_links_before, "app viewport links [%u], initially [%u]", links,
        zox_tst_viewport_links_before);
    const int2 window = zox_getv(app, WindowSize);
    zox_tst_check(int2_equals(window, zox_tst_viewport_window), "window size wasn't put back [%ix%i]", window.x, window.y);
}

void zox_tsts_viewport_cameras() {
    zox_tst_add("camera_viewport_spawn", zox_tst_camera_viewport_spawn_ready, zox_tst_camera_viewport_spawn_check, 30);
    zox_tst_set_setup("camera_viewport_spawn", zox_tst_ui_screen_setup_or(NULL), 1);
}
