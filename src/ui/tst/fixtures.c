// The ready callback runs once per frame. Allow input extraction and its observers to settle at each edge.
byte zox_tst_ui_click_at(int2 point, int* step) {
    if (*step == 6) {
        *step = 0;
        return 1;
    }
    zox_tst_mouse(point, *step >= 2 && *step < 4);
    (*step)++;
    return 0;
}

#if defined(zox_module_universe) && defined(zox_sdl)
// a player's screen as the game's (huds' spawn_player_screen): a game camera under its ui camera, drawn to the canvas'
//  render texture (zox_tst_ui_screen_setup); else the ui camera alone
static byte zox_tst_ui_fixture_screen;

// the screen's render texture once the shaders load (huds' game_ui_shaders_ready_event in a game)
void update_render_texture_post_processing(ecs* world, entity app);    // render_textures/fun, included after
extern entity prefab_label2t;   // elements2, included after

static void zox_tst_ui_fixture_shaders_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        update_render_texture_post_processing(world, zox_get_parent(world, it->entities[i]));
    }
}

static void zox_tst_ui_fixture_boot(ecs* world) {
    static byte spawned;
    if (spawned || zox_valid(local_game)) {    // a game booted (huds' fixture): its player's canvas, as a full app's
        return;
    }
    spawned = 1;
    zox_is_players = 0;
    const entity app = zox_tst_renderer_boot(world, "ui");
    if (!app) {
        return;
    }
    local_mouse = spawn_mouse(world);
    zox_link(world, local_mouse, AppLink, app);
    dbg_player = zox_new();
    zox_set_name_spawned(world, dbg_player, "ui_fixture_player");
    zox_setv(dbg_player, DeviceMode, zox_device_mode_keyboardmouse);
    zox_set_parent(world, local_mouse, dbg_player);
    local_keyboard = spawn_keyboard(world, prefab_keyboard);
    zox_link(world, local_keyboard, AppLink, app);
    zox_set_parent(world, local_keyboard, dbg_player);
    // in keyboard and mouse mode, its devices enabled as a game's first input does (the player has no
    //  device_switch_system: it's a bare entity); a disabled mouse's pointer hit nothing
    zox_set_tag(local_mouse, Disabled, 0);
    zox_set_tag(local_keyboard, Disabled, 0);
    // a touch switches it to touchscreen (device_switch_system, as a game's player), on its own touchscreen
    zox_setv(dbg_player, DeviceModeDirty, 0);
    zox_setv(dbg_player, LastDeviceMode, zox_device_mode_none);
    local_touchscreen = spawn_touchscreen(world, prefab_touchscreen);
    zox_link(world, local_touchscreen, AppLink, app);
    zox_set_parent(world, local_touchscreen, dbg_player);
    zox_players[0] = dbg_player;
    players_playing = 1;
    const int2 size = zox_getv(app, WindowSize);
    entity camera;
    if (zox_tst_ui_fixture_screen) {
        set_main_cameras(1);
        const entity2 cameras = spawn_player_cameras(world, app, dbg_player, zox_game_camera_mode,
            main_menu_camera_position, main_menu_camera_rotation, single_screen_to_canvas, int2_zero,
            scale_viewport(size), size);
        main_cameras[0] = cameras.x;
        ui_cameras[0] = cameras.y;
        camera = cameras.y;
        zox_on_add(zox_tst_ui_fixture_shaders_event, [none] rendering.ShadersReady);
    } else {
        camera = spawn_camera_ui(world, prefab_camera_ui, int2_zero, size, single_screen_to_canvas);
        zox_set_parent(world, camera, app);
        zox_link(world, app, ViewportCamera, camera);
    }
    const entity canvas = spawn_canvas(world, prefab_canvas, camera, size, single_screen_to_canvas, app);
    zox_link(world, app, CanvasLink, canvas);
    zox_link(world, dbg_player, CanvasLink, canvas);
    zox_link(world, canvas, PlayerLink, dbg_player);
    const entity pointer = zox_get_child_by_id(world, local_mouse, zox_id(ZevicePointer));
    // In the game, huds provides this prefab for the shared canvas tooltip and each 3D window's tooltip.
    ui_window3_tooltip_prefab = spawn_prefab_tooltip(world, prefab_label2t);
    zox_setv(ui_window3_tooltip_prefab, Prefab3, spawn_prefab_tooltip(world, zox_getv(prefab_label2t, Prefab3)));
    spawn_tooltip(world, ui_window3_tooltip_prefab, canvas, local_mouse, pointer);
}

void zox_tst_ui_fixture_setup(void) {
    zox_tst_ui_fixture_boot(zox_tst_world);
}

void zox_tst_ui_screen_setup(void) {
    zox_tst_ui_fixture_screen = 1;
    zox_tst_ui_fixture_boot(zox_tst_world);
}
#endif

// marks an app test; in a module build (no app booted) one without a setup of its own boots the ui fixture
void zox_tst_ui_set_app(const char* name) {
    zox_tst_set_app(name);
#if defined(zox_module_universe) && defined(zox_sdl)
    zox_tst_set_setup_default(name, zox_tst_ui_fixture_setup);
#endif
}

// Reuse the boot canvas and devices. An empty click activates mouse mode first (on the start menu it opens the main
//  menu, as any key does), then the canvas is cleared, so no boot menu covers the fixture's widgets.
entity zox_tst_ui_fixture_canvas(ecs* world) {
#if defined(zox_module_universe) && defined(zox_sdl)
    zox_tst_ui_fixture_boot(world);
#endif
    static byte clicked, cleared;
    static int click_step, settle;
    if (!zox_valid(dbg_player) || !zox_valid(main_app) || !files_are_ready(world, main_app)) {
        static char waiting_assets[96];
        snprintf(waiting_assets, sizeof(waiting_assets), "the UI fixture player [%i] app [%i] and assets [%i]",
            zox_valid(dbg_player), zox_valid(main_app), zox_valid(main_app) && files_are_ready(world, main_app));
        zox_tst_waiting = waiting_assets;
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
                if (!zox_has(child, Tooltip) && !zox_has(child, RenderTexture)) {   // the game screen's view stays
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

void zox_tst_ui_fixture_check(ecs* world) {
    (void) world;
    zox_tst_mouse_end();
}

static const color zox_tst_ui_red = { 255, 0, 0, 255 };
static const color zox_tst_ui_green = { 0, 255, 0, 255 };

// no texture still drawn by its graph (core Generating: a few frames after a spawn, a resize or a colour change)
byte zox_tst_ui_drawn(ecs* world) {
    return !zox_count_types(Generating);
}

void zox_tst_ui_capture(const char* name) {
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(name));
}

byte zox_tst_ui_pixel_is(const byte* pixels, int2 size, int2 point, color expected) {
    if (!pixels || point.x < 0 || point.y < 0 || point.x >= size.x || point.y >= size.y) {
        return 0;
    }
    const byte* pixel = zox_tst_pixel(pixels, size, point.x, size.y - 1 - point.y);
    return abs(pixel[0] - expected.r) < 16 && abs(pixel[1] - expected.g) < 16 && abs(pixel[2] - expected.b) < 16;
}
