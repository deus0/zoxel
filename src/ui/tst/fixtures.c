// The ready callback runs once per frame. Allow input extraction and its observers to settle at each edge.
static byte zox_tst_ui_click_at(int2 point, int* step) {
    if (*step == 6) {
        *step = 0;
        return 1;
    }
    zox_tst_mouse(point, *step >= 2 && *step < 4);
    (*step)++;
    return 0;
}

#if defined(zox_module_universe) && defined(zox_sdl)
static void zox_tst_ui_fixture_boot(ecs* world) {
    static byte spawned;
    if (spawned) {
        return;
    }
    spawned = 1;
    zox_is_players = 0;
    if (initialize_pathing("ui") == EXIT_FAILURE || initialize_sdl("ui") == EXIT_FAILURE) {
        zox_tst_check(0, "the UI fixture couldn't initialize its platform");
        zox_tst_end("UI fixture platform initialization failed");
    }
    const entity app = spawn_engine_app(world, "ui");
    if (!app || zox_init_glew() == EXIT_FAILURE || initialize_rendering(render_backend) == EXIT_FAILURE) {
        zox_tst_check(0, "the UI fixture couldn't initialize rendering");
        zox_tst_end("UI fixture rendering initialization failed");
    }
    local_mouse = spawn_mouse(world);
    zox_link(world, local_mouse, AppLink, app);
    dbg_player = zox_new();
    zox_set_name_spawned(world, dbg_player, "ui_fixture_player");
    zox_setv(dbg_player, DeviceMode, zox_device_mode_keyboardmouse);
    zox_set_parent(world, local_mouse, dbg_player);
    zox_players[0] = dbg_player;
    players_playing = 1;
    const int2 size = zox_getv(app, WindowSize);
    const entity camera = spawn_camera_ui(world, prefab_camera_ui, int2_zero, size, single_screen_to_canvas);
    zox_set_parent(world, camera, app);
    zox_link(world, app, ViewportCamera, camera);
    const entity canvas = spawn_canvas(world, prefab_canvas, camera, size, single_screen_to_canvas, app);
    zox_link(world, app, CanvasLink, canvas);
    zox_link(world, dbg_player, CanvasLink, canvas);
    zox_link(world, canvas, PlayerLink, dbg_player);
    spawn_file_manager(world, app);
}

static void zox_tst_ui_fixture_setup(void) {
    zox_tst_ui_fixture_boot(zox_tst_world);
}
#endif

// Reuse the boot canvas and devices. An empty click activates mouse mode first (on the start menu it opens the main
//  menu, as any key does), then the canvas is cleared, so no boot menu covers the fixture's widgets.
static entity zox_tst_ui_fixture_canvas(ecs* world) {
#if defined(zox_module_universe) && defined(zox_sdl)
    zox_tst_ui_fixture_boot(world);
#endif
    static byte clicked, cleared;
    static int click_step, settle;
    if (!zox_valid(dbg_player) || !zox_valid(main_app) || !files_are_ready(world, main_app)) {
        zox_tst_waiting = "the UI fixture player and assets";
        return 0;
    }
    const entity canvas = zox_valid(dbg_player) ? zox_get_link(world, dbg_player, CanvasLink) : 0;
    CanvasViewport viewport;
    const byte viewport_ready = get_canvas_viewport(world, canvas, &viewport);
    const entity pointer = zox_tst_mouse_pointer(world, dbg_player);
    static char waiting[160];
    snprintf(waiting, sizeof(waiting), "the UI fixture canvas (canvas [%i] viewport [%i] mouse pointer [%i] clicked [%i] cleared [%i] settle [%i])",
        zox_valid(canvas), viewport_ready, zox_valid(pointer), clicked, cleared, settle);
    zox_tst_waiting = waiting;
    if (!viewport_ready || !pointer) {
        return 0;
    }
    if (!clicked) {
        clicked = zox_tst_ui_click_at(int2_add(viewport.position, (int2) { 8, 8 }), &click_step);
        return 0;
    }
    if (settle < 4) {
        settle++;   // what the click opened spawns
        return 0;
    }
    if (!cleared) {
        zox_defer_begin();
        iter children = zox_children(world, canvas);
        while (zox_children_next(children)) {
            for (int i = 0; i < children.count; i++) {
                const entity child = children.entities[i];
                if (!zox_has(child, Tooltip)) {
                    zox_delete(child);
                }
            }
        }
        zox_defer_end();
        cleared = 1;
        return 0;
    }
    return canvas;
}

static void zox_tst_ui_fixture_check(ecs* world) {
    (void) world;
    zox_tst_mouse_end();
}

static const color zox_tst_ui_red = { 255, 0, 0, 255 };
static const color zox_tst_ui_green = { 0, 255, 0, 255 };

static void zox_tst_ui_capture(const char* name) {
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(name));
}

static byte zox_tst_ui_pixel_is(const byte* pixels, int2 size, int2 point, color expected) {
    if (!pixels || point.x < 0 || point.y < 0 || point.x >= size.x || point.y >= size.y) {
        return 0;
    }
    const byte* pixel = zox_tst_ppm_pixel(pixels, size, point.x, size.y - 1 - point.y);
    return abs(pixel[0] - expected.r) < 16 && abs(pixel[1] - expected.g) < 16 && abs(pixel[2] - expected.b) < 16;
}
