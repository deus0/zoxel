// tst: split_join, a second player joins on the main menu, gets half the window as a game loads, gives it back, leaves
//  - the menus alone, no world (the whole flow is manual, tst split_screen)
//  - a gamepad plugged in (the app's): its A joins a second player with it, both on the join ui, no screen of its own
//  - a game's loading (game_state_split_screen): each player's cameras and canvas in their half
//  - its end (end_split_screen): the first player's fill the window again
//  - its B leaves: the gamepad is the first player's, alone on the join ui
static int zox_tst_sjoin_stage = 0;

// the join ui's player labels (P1, P2..)
static inline int zox_tst_sscreen_join_labels(ecs* world, entity canvas) {
    int count = 0;
    iter it2 = zox_children(world, canvas);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            const entity e = it2.entities[j];
            if (!zox_has(e, PlayerJoinUI) || !zox_has(e, TextData)) {
                continue;
            }
            char* text = get_zext_text(zox_get(e, TextData));
            count += text && text[0] == 'P';
            free(text);
        }
    }
    return count;
}

// each player's cameras and canvas in their cell of the window
static inline void zox_tst_sscreen_check_screens(ecs* world, int count, const char* when) {
    const int2 window = zox_getv(main_app, WindowSize);
    zox_tst_check(main_cameras_count == count, "%s: [%i] main cameras, expected [%i]", when, main_cameras_count, count);
    for (int i = 0; i < count && i < players_playing; i++) {
        const float4 cell = viewport_grid_cell(i, count, 1);
        const entity player = zox_players[i];
        const entity camera = zox_get_link(world, player, CameraLink);
        const entity canvas = zox_get_link(world, player, CanvasLink);
        zox_tst_check(zox_valid(camera) && camera == main_cameras[i], "%s: player [%i]'s camera isn't main camera [%i]", when, i + 1, i);
        zox_tst_check(zox_valid(canvas), "%s: player [%i] has no canvas", when, i + 1);
        if (!zox_valid(camera) || !zox_valid(canvas)) {
            continue;
        }
        // the first player's game camera hears 3D sounds, the mixer from where it is
        zox_tst_check(zox_has(camera, SoundListener) == (i == 0), "%s: player [%i]'s camera %s the sound listener",
            when, i + 1, i == 0 ? "isn't" : "is also");
        if (i == 0) {
            float3 listener = float3_zero;
            float4 rotation;
            zox_tst_check(get_sound_listener(world, &listener, &rotation), "%s: no sound listener", when);
            const float off = float3_distance(listener, zox_getv(camera, Position3D));
            zox_tst_check(off < 0.5f, "%s: the sound listener is [%.2f] from the camera", when, off);
        }
        zox_tst_camera_in_cell(world, camera, window, cell, when);
        zox_tst_camera_in_cell(world, zox_get_link(world, canvas, CameraLink), window, cell, when);
        const int2 size = zox_getv(canvas, LayoutSize);
        const int2 expected = screen_to_canvas_size(window, cell);
        zox_tst_check(int2_equals(size, expected), "%s: player [%i]'s canvas [%ix%i], expected [%ix%i]",
            when, i + 1, size.x, size.y, expected.x, expected.y);
    }
}

// a player's cameras and canvas laid out in its cell, their viewports a frame or two after the cell's set
static byte zox_tst_sjoin_laid(ecs* world, int count) {
    const int2 window = zox_getv(main_app, WindowSize);
    for (int i = 0; i < count; i++) {
        const entity canvas = zox_get_link(world, zox_players[i], CanvasLink);
        const int2 size = screen_to_canvas_size(window, viewport_grid_cell(i, count, 1));
        if (!zox_valid(canvas) || !zox_valid(zox_get_link(world, zox_players[i], CameraLink)) ||
            !int2_equals(zox_getv(canvas, LayoutSize), size)) {
            return 0;
        }
    }
    return 1;
}

static byte zox_tst_split_join_ready(ecs* world) {
    const entity player = zox_players[0];
    const entity canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
    if (!zox_valid(canvas)) {
        zox_tst_waiting = "the player's canvas";
        return 0;
    }
    const entity game = zox_get_link(world, player, GameLink);
    const int labels = zox_tst_sscreen_join_labels(world, canvas);
    zox_tst_progress(zox_tst_sjoin_stage);
    switch (zox_tst_sjoin_stage) {
        case 0:
            zox_tst_waiting = "the main menu, the first player alone on its join ui";
            if (!zox_tst_main_menu(world, player, canvas) || labels != 1) {
                return 0;
            }
            zox_tst_pad = zox_tst_spawn_pad(world, player);
            zox_set_parent(world, zox_tst_pad, main_app);
            break;
        case 1:
            zox_tst_waiting = "the gamepad's A to join a second player";
            zox_tst_pad_held[zox_btn_a] = 1;
            if (players_playing != 2 || labels != 2) {
                return 0;
            }
            zox_tst_pad_held[zox_btn_a] = 0;
            zox_tst_check(zox_get_link(world, zox_players[1], GamepadLink) == zox_tst_pad &&
                zox_get_parent(world, zox_tst_pad) == zox_players[1], "the gamepad isn't the second player's");
            zox_tst_check(zox_getv(player, DeviceMode) != zox_device_mode_gamepad, "the first player took the gamepad");
            zox_tst_check(!zox_get_link(world, zox_players[1], CanvasLink) &&
                !zox_get_link(world, zox_players[1], CameraLink), "the second player has a screen on the main menu");
            zox_tst_sscreen_check_screens(world, 1, "main menu");
            game_state_split_screen(world, game, zox_game_load_start);
            break;
        case 2:
            zox_tst_waiting = "each player's half of the window";
            if (!zox_tst_sjoin_laid(world, 2)) {
                return 0;
            }
            zox_tst_sscreen_check_screens(world, 2, "a game loading");
            end_split_screen(world);
            break;
        case 3:
            zox_tst_waiting = "the first player's screen to fill the window";
            if (!zox_tst_sjoin_laid(world, 1)) {
                return 0;
            }
            zox_tst_check(!zox_get_link(world, zox_players[1], CanvasLink) &&
                !zox_get_link(world, zox_players[1], CameraLink), "the second player's screen stayed after the game");
            zox_tst_sscreen_check_screens(world, 1, "the game over");
            break;
        case 4:
            zox_tst_waiting = "the gamepad's B to leave";
            zox_tst_pad_held[zox_btn_b] = 1;
            if (players_playing != 1 || labels != 1) {
                return 0;
            }
            zox_tst_pad_held[zox_btn_b] = 0;
            zox_tst_check(zox_get_parent(world, zox_tst_pad) == player, "the gamepad isn't the first player's again");
            return 1;
    }
    zox_tst_sjoin_stage++;
    return 0;
}

static void zox_tst_split_join_check(ecs* world) {
    (void) world;
}
