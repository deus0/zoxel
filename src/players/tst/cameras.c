// Player-facing camera integration: split-screen joining and viewport downscale through app window resizes.
byte zox_tst_splitscreen_stage = 0;
int zox_tst_splitscreen_frames = 0;

void zox_tst_camera_split_screen_setup() {
    is_split_screen = 1;
}

byte zox_tst_camera_split_screen_ready(ecs* world) {
    zox_tst_splitscreen_frames++;
    zox_tst_progress(zox_tst_splitscreen_frames);
    zox_tst_waiting = "the first player's cameras and the second player joined";
    // what it checks there, not a count of frames (a few hundred at most: then the checks say what's missing)
    const byte ready = zox_valid(main_app) && zox_valid(main_cameras[0]) && zox_valid(ui_cameras[0]) &&
        players_playing == 2;
    if (!ready && zox_tst_splitscreen_frames < 300) {
        return 0;
    }
    const int2 window = zox_getv(main_app, WindowSize);
    zox_tst_check(players_playing == 2, "[%i] players, --splitscreen joins a second", players_playing);
    zox_tst_check(main_cameras_count == 1, "[%i] main cameras on the menus, one until a game starts", main_cameras_count);
    zox_tst_check(!main_cameras[1] && !ui_cameras[1], "a second camera on the menus");
    zox_tst_camera_in_cell(world, main_cameras[0], window, viewport_grid_cell(0, 1, 1), "menus");
    zox_tst_camera_in_cell(world, ui_cameras[0], window, viewport_grid_cell(0, 1, 1), "menus");
    if (players_playing == 2) {
        zox_tst_check(!zox_get_link(world, zox_players[1], CameraLink), "the second player has a camera on the menus");
        zox_tst_check(!zox_get_link(world, zox_players[1], CanvasLink), "the second player has a canvas on the menus");
    }
    return 1;
}

void zox_tst_camera_split_screen_check(ecs* world) {
    (void) world;
}

byte zox_tst_downscale_stage = 0;
int zox_tst_downscale_frames = 0;
int2 zox_tst_downscale_window;
entity zox_tst_downscale_camera = 0;

void zox_tst_camera_downscale_setup() {
    viewport_downscale = 4;
}

byte zox_tst_camera_downscale_ready(ecs* world) {
    zox_tst_downscale_frames++;
    zox_tst_progress(zox_tst_downscale_stage * 1000 + zox_tst_downscale_frames);
    const entity game_camera = main_cameras[0];
    if (zox_tst_downscale_stage == 0) {
        zox_tst_waiting = "the game camera's size";
        if (!zox_valid(main_app) || !zox_valid(game_camera) || !zox_getv(game_camera, PixelSize).x) {
            return 0;
        }
        zox_tst_downscale_window = zox_getv(main_app, WindowSize);
        zox_tst_check(zox_has(game_camera, RenderCamera), "the game camera doesn't draw to a texture");
        const int2 size = zox_getv(game_camera, PixelSize);
        const int2 expected = int2_scale1(zox_tst_downscale_window, 0.25f);
        zox_tst_check(int2_equals(size, expected), "game camera [%ix%i] isn't a quarter of the window [%ix%i]",
            size.x, size.y, zox_tst_downscale_window.x, zox_tst_downscale_window.y);
        zox_tst_downscale_camera = spawn_viewport_camera(world, main_app, float3_zero, quaternion_identity, 60, single_screen_to_canvas);
        zox_tst_downscale_stage = 1;
        zox_tst_downscale_frames = 0;
        return 0;
    }
    if (zox_tst_downscale_stage == 1) {
        zox_tst_waiting = "the viewport camera's size";
        if (!zox_getv(zox_tst_downscale_camera, PixelSize).x && zox_tst_downscale_frames < 300) {
            return 0;
        }
        zox_tst_camera_in_cell(world, zox_tst_downscale_camera, zox_tst_downscale_window, single_screen_to_canvas, "spawned");
        const int2 size = zox_getv(zox_tst_downscale_camera, PixelSize);
        const int2 quarter = int2_scale1(zox_tst_downscale_window, 0.25f);
        zox_tst_check(int2_equals(size, quarter), "a viewport camera [%ix%i] isn't a quarter of the window [%ix%i]", size.x,
            size.y, zox_tst_downscale_window.x, zox_tst_downscale_window.y);
        zox_tst_camera_resize_window(world, (int2) { 800, 400 });
        zox_tst_downscale_stage = 2;
        zox_tst_downscale_frames = 0;
        return 0;
    }
    zox_tst_waiting = "the cameras to resize";
    const int2 game_size = zox_getv(game_camera, PixelSize);
    const int2 screen_size = zox_getv(zox_tst_downscale_camera, PixelSize);
    const int2 quarter = int2_scale1(zox_tst_downscale_window, 0.25f);
    if ((int2_equals(game_size, quarter) || int2_equals(screen_size, quarter)) && zox_tst_downscale_frames < 300) {
        return 0;
    }
    zox_tst_check(int2_equals(game_size, ((int2) { 200, 100 })), "resized game camera [%ix%i], expected [200x100]", game_size.x, game_size.y);
    zox_tst_check(int2_equals(screen_size, ((int2) { 200, 100 })), "resized viewport camera [%ix%i], expected [200x100]", screen_size.x, screen_size.y);
    zox_tst_camera_resize_window(world, zox_tst_downscale_window);
    zox_delete(zox_tst_downscale_camera);
    return 1;
}

void zox_tst_camera_downscale_check(ecs* world) {
    (void) world;
}

void zox_tsts_player_cameras() {
    zox_tst_add("camera_split_screen", zox_tst_camera_split_screen_ready, zox_tst_camera_split_screen_check, 30);
    zox_tst_set_setup("camera_split_screen", zox_tst_camera_split_screen_setup, 1);
    zox_tst_add("camera_downscale", zox_tst_camera_downscale_ready, zox_tst_camera_downscale_check, 30);
    zox_tst_set_setup("camera_downscale", zox_tst_camera_downscale_setup, 1);
    zox_tst_set_app("camera_split_screen");
    zox_tst_set_app("camera_downscale");
}
