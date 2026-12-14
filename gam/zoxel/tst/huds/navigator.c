// tst: navigator, the taskbar's uis stepped through by LT and RT on a gamepad (huds/sys/navigator.c), 2D
//  - every navigator alike: a gamepad here, a headset's triggers in xr_navigator (3D, on the simulator)
//  - in a game on the test level, a gamepad (zox_tst_spawn_pad) given to the player, its buttons pressed in the
//    inputs phase as a real one's are (zox_tst_pad_system)
//  - Y opens the game menus (the game going on): the first frame lit, its ui open
//  - RT: the next frame lit, the first's not; LT: back
//  - then RT round every ui: each one opens (not a closing one)
//  - Start pauses the game: its pause menu (not a game menu, no taskbar frame), the selection in it; Start resumes
//  - run: bash bsh/tst.sh navigator
int zox_tst_nav2_pause = -1;            // the pause menu's frame in the row
int zox_tst_nav2_count = 0;
byte zox_tst_nav2_selected_paused = 0;  // the selection in the pause menu, paused
byte zox_tst_nav2_rb = 0;               // RT lit the next frame, unlit the pause one
byte zox_tst_nav2_lb = 0;               // LT lit the pause one, the selection back in it
int zox_tst_nav2_round = 0;
int zox_tst_nav2_round_open = 0;
char zox_tst_nav2_closed[256] = "";

static inline byte zox_tst_nav2_lit(ecs* world, entity canvas, int index) {
    entity frames[navigator_frames_max];
    const int count = navigator_frames(world, canvas, frames);
    return index >= 0 && index < count && zox_getv(frames[index], ActiveState);
}

// the gamepad's selection is within the canvas's MenuPaused
static inline byte zox_tst_nav2_selected_in_pause(ecs* world, entity canvas) {
    if (!zox_valid(canvas)) {
        return 0;
    }
    const entity menu = zox_get_child_by_id(world, canvas, zox_id(MenuPaused));
    const entity target = zox_valid(zox_tst_pad) ? zox_getv(zox_tst_pad, Target) : 0;
    return zox_valid(menu) && zox_valid(target) && zox_get_parent_by_id(world, target, zox_id(Window)) == menu;
}

// the ui open for frame index (not one closing)
static inline entity zox_tst_nav2_open(ecs* world, entity canvas, int index) {
    entity frames[navigator_frames_max];
    const int count = navigator_frames(world, canvas, frames);
    if (index < 0 || index >= count) {
        return 0;
    }
    const entity id = zox_getv(frames[index], TaskbarWindowID);
    entity found = 0;
    iter it = zox_children(world, canvas);
    while (zox_children_next(it)) {
        for (int j = 0; j < it.count; j++) {
            if (zox_has_id(it.entities[j], id) && !zox_has(it.entities[j], UIClosing)) {
                found = it.entities[j];
            }
        }
    }
    return found;
}

byte zox_tst_nav2_menu_playing = 0;        // in the game menus the game wasn't paused
byte zox_tst_nav2_pause_menu = 0;          // Start: the game paused, its pause menu up, the selection in it
byte zox_tst_nav2_pause_off_taskbar = 0;   // the pause menu has no taskbar frame
byte zox_tst_nav2_resumed = 0;             // Start again: playing, the pause menu gone

byte zox_tst_navigator_ready(ecs* world) {
    if (zox_tst_nav2_stage == 0) {
        if (!zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        zox_tst_pad = zox_tst_spawn_pad(world, zox_players[0]);
        zox_tst_nav2_next();
        return 0;
    }
    const entity player = zox_players[0];
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const entity game = zox_get_link(world, player, GameLink);
    const int f = ++zox_tst_nav2_frames;
    zox_tst_progress(zox_tst_nav2_stage * 1000 + f);
    memset(zox_tst_pad_held, 0, sizeof(zox_tst_pad_held));
    zox_tst_pad_stick = float2_zero;
    switch (zox_tst_nav2_stage) {
        case 1:
            zox_tst_waiting = "Y opening the game menus";
            // a first touch (the stick) switches the player to the gamepad, then Y once its body's made
            {
                static int moded = 0;
                if (!moded) {
                    zox_tst_pad_stick = (float2) { 0, (f % 20) < 4 ? 0.5f : 0 };
                    // its body made first (the mirror shows it: with no mesh yet it doesn't open)
                    const entity skeleton = get_skeleton(world, get_linked_character(world, player));
                    if (zox_getv(player, DeviceMode) == zox_device_mode_gamepad && zox_valid(skeleton) &&
                        zox_valid(zox_get_link(world, skeleton, ActiveMesh))) {
                        moded = f;
                    }
                    return f > 600;
                }
                zox_tst_pad_held[zox_btn_y] = f >= moded + 20 && f < moded + 24;
            }
            if (f > 60 && zox_getv(player, PlayerState) == zox_player_state_paused) {
                entity frames[navigator_frames_max];
                zox_tst_nav2_count = navigator_frames(world, canvas, frames);
                zox_tst_nav2_pause = 0;     // the first game menu opens
                zox_tst_nav2_menu_playing = zox_getv(game, GameState) == zox_game_state_playing;
                // (the first, the mirror, has nothing to select)
                if (zox_tst_nav2_lit(world, canvas, 0) || f > 200) {
                    zox_tst_nav2_selected_paused = zox_tst_nav2_lit(world, canvas, 0);
                    for (int i = 0; i < zox_tst_nav2_count; i++) {
                        if (zox_getv(frames[i], TaskbarWindowID) == zox_id(MenuPaused)) {
                            zox_tst_nav2_pause_off_taskbar = 2;     // it has one
                        }
                    }
                    zox_tst_nav2_next();
                }
            }
            return f > 600;
        case 2:
            zox_tst_waiting = "RT";
            zox_tst_pad_held[zox_btn_rt] = f >= 2 && f < 6;
            if (f == 30) {
                zox_tst_nav2_rb = zox_tst_nav2_count > 1 && zox_tst_nav2_lit(world, canvas, 1) && !zox_tst_nav2_lit(world, canvas, 0);
                zox_tst_nav2_next();
            }
            return 0;
        case 3:
            zox_tst_waiting = "LT";
            zox_tst_pad_held[zox_btn_lt] = f >= 2 && f < 6;
            if (f >= 30) {
                zox_tst_nav2_lb = zox_tst_nav2_lit(world, canvas, 0) && !zox_tst_nav2_lit(world, canvas, 1);
                zox_tst_nav2_next();
            }
            return 0;
        case 4:
            zox_tst_waiting = "RT round every ui";
            {
                const int step = (f - 1) / 40, at = (f - 1) % 40;
                if (step >= zox_tst_nav2_count) {
                    zox_tst_nav2_next();
                    return 0;
                }
                zox_tst_pad_held[zox_btn_rt] = at >= 2 && at < 6;
                if (at == 30) {
                    const int index = (1 + step) % zox_tst_nav2_count;
                    zox_tst_nav2_round++;
                    if (zox_valid(zox_tst_nav2_open(world, canvas, index))) {
                        zox_tst_nav2_round_open++;
                    } else {
                        entity frames[navigator_frames_max];
                        navigator_frames(world, canvas, frames);
                        const size_t used = strlen(zox_tst_nav2_closed);
                        snprintf(zox_tst_nav2_closed + used, sizeof(zox_tst_nav2_closed) - used, " [%s]",
                            zox_getn(zox_getv(frames[index], TaskbarWindowID)));
                    }
                }
            }
            return 0;
        case 5:
            zox_tst_waiting = "Start pausing the game";
            zox_tst_pad_held[zox_btn_start] = f >= 2 && f < 6;
            // the pause menu's on the shared canvas, one for every player (huds/fun/pause_canvas.c)
            if (f > 30 && zox_getv(game, GameState) == zox_game_state_paused &&
                (zox_tst_nav2_selected_in_pause(world, shared_canvas) || f > 200)) {
                zox_tst_nav2_pause_menu = zox_tst_nav2_selected_in_pause(world, shared_canvas);
                zox_tst_nav2_next();
            }
            return f > 300;
        case 6:
            zox_tst_waiting = "Start resuming";
            zox_tst_pad_held[zox_btn_start] = f >= 2 && f < 6;
            if (f > 60 && zox_getv(game, GameState) == zox_game_state_playing && !zox_valid(shared_canvas)) {
                zox_tst_nav2_resumed = 1;
                return 1;
            }
            return f > 300;
    }
    return 0;
}

void zox_tst_navigator_check(ecs* world) {
    (void) world;
    zox_log("[tst] navigator: [%i] frames, the first selected [%i], playing in the menus [%i], RT [%i], LT [%i], round [%i] of [%i] opened, not:%s; paused menu [%i], resumed [%i]",
        zox_tst_nav2_count, zox_tst_nav2_selected_paused, zox_tst_nav2_menu_playing, zox_tst_nav2_rb, zox_tst_nav2_lb,
        zox_tst_nav2_round_open, zox_tst_nav2_round, zox_tst_nav2_closed, zox_tst_nav2_pause_menu, zox_tst_nav2_resumed);
    zox_tst_check(zox_tst_nav2_selected_paused, "Y: the first game menu isn't open");
    zox_tst_check(zox_tst_nav2_menu_playing, "in the game menus the game was paused");
    zox_tst_check(zox_tst_nav2_pause_off_taskbar != 2, "the pause menu is a game menu (a taskbar frame)");
    zox_tst_check(zox_tst_nav2_rb, "RT didn't step to the next ui");
    zox_tst_check(zox_tst_nav2_lb, "LT didn't step back to the first ui");
    zox_tst_check(zox_tst_nav2_round == zox_tst_nav2_count && zox_tst_nav2_round_open == zox_tst_nav2_count,
        "RT round the taskbar opened [%i] of [%i], not:%s", zox_tst_nav2_round_open, zox_tst_nav2_count, zox_tst_nav2_closed);
    zox_tst_check(zox_tst_nav2_pause_menu, "Start: the game didn't pause with its pause menu, the selection in it");
    zox_tst_check(zox_tst_nav2_resumed, "Start again didn't resume the game, the pause menu gone");
}
