// tst: the game menus in VR (doc/design/vr.md Inputs), in play on the huds fixture, the navigator off (a gamepad device
//  beside the controllers navigating, as a headset's); Y opens them, then
//  - xr_pointer_triggers: LT and RT pressed with the rays off any ui (held down): no step, the same frames lit
//  - xr_menus_actionbar: the action bar stays open with them, the right ray picks its slot (in the menus a click on it
//    moves items, as the inventory's)
//  - xr_one_window: two game windows opened in turn by their frames: only the second stays open (the action bar beside)
//  - xr_one_window_closed: as xr_one_window but close_game_uis closes A between the two: only B stays open
//  - run: bash bsh/tst.sh xr_one_window
int zox_tst_xr_gw_stage = 0;
byte zox_tst_xr_gw_test = 1;            // the stage tested (1 to 4) after the menus open
int zox_tst_xr_gw_frames = 0;
int zox_tst_xr_gw_lit = -1;             // the lit frames' mask before the triggers
byte zox_tst_xr_gw_stepped = 0;         // the triggers changed it
byte zox_tst_xr_gw_actionbar = 0;       // the action bar open with the menus
byte zox_tst_xr_gw_picked = 0;          // the right ray on the action bar's slot
entity zox_tst_xr_gw_second = 0;        // the second window's frame
int zox_tst_xr_gw_open = -1;            // game windows open after the second (not the action bar)
byte zox_tst_xr_gw_second_open = 0;

#define zox_tst_xr_gw_slot 2

// the 3D action bar's frame for a slot
static inline entity zox_tst_xr_sel_frame(ecs* world, int slot) {
    const entity canvas = zox_get_link(world, zox_players[0], CanvasLink);
    const entity grid = get_window_grid(world, zox_get_child_by_id(world, canvas, zox_id(MenuActions)));
    entity frames[zox_children_capacity];
    const uint count = zox_valid(grid) ? zox_get_children(world, grid, frames, zox_children_capacity) : 0;
    for (uint i = 0; i < count; i++) {
        if (zox_has(frames[i], ChildIndex) && (int) zox_getv(frames[i], ChildIndex) == slot) {
            return frames[i];
        }
    }
    return 0;
}

// the taskbar's frames lit, a bit each; of them the game windows (not the action bar, a hud) in games
static int zox_tst_xr_gw_lit_mask(ecs* world, entity canvas, entity* frames, int* count, int* games) {
    *count = navigator_frames(world, canvas, frames);
    int mask = 0;
    *games = 0;
    for (int i = 0; i < *count; i++) {
        const byte lit = zox_getv(frames[i], ActiveState) != 0;
        mask |= lit << i;
        *games += lit && zox_getv(frames[i], TaskbarWindowID) != zox_id(MenuActions);
    }
    return mask;
}

static void zox_tst_xr_gw_next(void) {
    zox_tst_xr_gw_stage++;
    zox_tst_xr_gw_frames = 0;
}

// toggles the first game window frame not open and not the second's yet (its window opens or closes)
static void zox_tst_xr_gw_open_another(ecs* world, entity player, entity* frames, int count) {
    for (int i = 0; i < count; i++) {
        const entity window_id = zox_getv(frames[i], TaskbarWindowID);
        if (!zox_getv(frames[i], ActiveState) && window_id != zox_id(MenuActions) && frames[i] != zox_tst_xr_gw_second) {
            zox_tst_xr_gw_second = frames[i];
            taskbar_frame_toggle(world, frames[i], player);
            break;
        }
    }
}

byte zox_tst_xr_game_windows_ready(ecs* world) {
    if (!zox_tst_xr_huds_ready(world)) {
        return 0;
    }
    const entity player = zox_players[0];
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const int f = ++zox_tst_xr_gw_frames;
    zox_tst_progress(zox_tst_xr_gw_stage * 1000 + f);
    entity frames[navigator_frames_max];
    int count, games;
    const int mask = zox_tst_xr_gw_lit_mask(world, canvas, frames, &count, &games);
    xr_script_buttons[zox_btn_y] = zox_tst_xr_gw_stage == 0 && f >= 30 && f < 34;
    xr_script_buttons[zox_btn_lt] = xr_script_buttons[zox_btn_rt] = 0;
    switch (zox_tst_xr_gw_stage) {
        case 0:
            zox_tst_waiting = "Y, the game menus up";
            if (f == 1) {
                // the headset's own gamepad beside its controllers, navigating (the Quest's, as the play test had)
                xr_navigator_set(world, 0);
                zox_tst_spawn_pad(world, player);
            }
            if (f > 90 && zox_getv(player, PlayerState) == zox_player_state_paused && count) {
                zox_tst_xr_gw_lit = mask;
                zox_tst_xr_gw_next();
                zox_tst_xr_gw_stage = zox_tst_xr_gw_test;
            }
            return f > 600;
        case 1:
            zox_tst_waiting = "LT and RT, the rays off the uis";
            for (byte h = 0; h < 2; h++) {
                xr_script_point_on[h] = 1;
                xr_script_point_euler[h] = (float3) { -1.4f, 0, 0 };
            }
            xr_script_buttons[zox_btn_rt] = f >= 22 && f < 26;
            xr_script_buttons[zox_btn_lt] = f >= 32 && f < 36;
            if (f == 30) {
                zox_tst_xr_gw_stepped = mask != zox_tst_xr_gw_lit;  // RT's, before LT steps back
            }
            if (f == 60) {
                zox_tst_xr_gw_stepped |= mask != zox_tst_xr_gw_lit;
                xr_script_point_on[0] = xr_script_point_on[1] = 0;
                return 1;
            }
            return 0;
        case 2:
            zox_tst_waiting = "the right ray on the action bar's slot";
            {
                const entity actionbar = zox_get_child_by_id(world, canvas, zox_id(MenuActions));
                zox_tst_xr_gw_actionbar |= zox_valid(actionbar) && !zox_has(actionbar, UIClosing);
                // the hands held ahead, the right aimed at the slot (as tst xr_action_select)
                const entity slot = zox_valid(actionbar) ? zox_tst_xr_sel_frame(world, zox_tst_xr_gw_slot) : 0;
                if (f == 1) {
                    zox_tst_xr_aims_hold();
                } else if (f >= 10 && zox_valid(slot)) {
                    const entity canvas3 = zox_get_parent_by_id(world, slot, zox_id(Canvas3));
                    zox_tst_xr_aim_at(world, xr_hand_right, zox_tst_xr_canvas_point(world, canvas3, zox_getv(slot, Position2)));
                }
                if (f == 40) {
                    const entity target = zox_tst_xr_menu_ray_target(world);
                    zox_tst_xr_gw_picked = zox_valid(target) && (target == slot || zox_get_parent(world, target) == slot);
                    xr_sim_script_aims_on = 0;
                    return 1;
                }
            }
            return 0;
        case 3:
            zox_tst_waiting = "two game windows opened in turn";
            if (f == 1 || f == 30) {
                // the first frame of a game window not open (f 1), then another (f 30)
                zox_tst_xr_gw_open_another(world, player, frames, count);
            }
            if (f == 60) {
                zox_tst_xr_gw_open = games;
                zox_tst_xr_gw_second_open = zox_valid(zox_tst_xr_gw_second) && zox_getv(zox_tst_xr_gw_second, ActiveState);
                return 1;
            }
            return 0;
        case 4:
            zox_tst_waiting = "a window opened after the last was closed";
            if (f == 1 || f == 60) {
                // the first frame of a game window not open (f 1), then another after close_game_uis (f 60)
                zox_tst_xr_gw_open_another(world, player, frames, count);
            }
            if (f == 30) {
                close_game_uis(world, canvas);
            }
            if (f == 90) {
                zox_tst_xr_gw_open = games;
                zox_tst_xr_gw_second_open = zox_valid(zox_tst_xr_gw_second) && zox_getv(zox_tst_xr_gw_second, ActiveState);
                return 1;
            }
            return 0;
    }
    return 0;
}

void zox_tst_xr_game_windows_check(ecs* world) {
    (void) world;
    zox_log("[tst] xr game windows: lit [%i] stepped [%i], action bar [%i] picked [%i], game windows open [%i] second [%i]",
        zox_tst_xr_gw_lit, zox_tst_xr_gw_stepped, zox_tst_xr_gw_actionbar, zox_tst_xr_gw_picked, zox_tst_xr_gw_open,
        zox_tst_xr_gw_second_open);
    zox_tst_check(zox_tst_xr_gw_lit > 0, "no game window lit as the menus opened");
    if (zox_tst_xr_gw_test == 1) {
        zox_tst_check(!zox_tst_xr_gw_stepped, "LT or RT stepped the taskbar with the navigator off");
    } else if (zox_tst_xr_gw_test == 2) {
        zox_tst_check(zox_tst_xr_gw_actionbar, "the action bar wasn't open with the game menus");
        zox_tst_check(zox_tst_xr_gw_picked, "the right ray didn't pick the action bar's slot");
    } else {
        zox_tst_check(zox_tst_xr_gw_open == 1 && zox_tst_xr_gw_second_open, "[%i] game windows open, the second's [%i]",
            zox_tst_xr_gw_open, zox_tst_xr_gw_second_open);
    }
}

void zox_tst_xr_menus_actionbar_setup() {
    zox_tst_xr_stick_setup();
    zox_tst_xr_gw_test = 2;
}

void zox_tst_xr_one_window_setup() {
    zox_tst_xr_stick_setup();
    zox_tst_xr_gw_test = 3;
}

void zox_tst_xr_one_window_closed_setup() {
    zox_tst_xr_stick_setup();
    zox_tst_xr_gw_test = 4;
}

void zox_tsts_xr_game_windows(ecs* world) {
    zox_tst_add("xr_pointer_triggers", zox_tst_xr_game_windows_ready, zox_tst_xr_game_windows_check, 120);
    zox_tst_set_setup("xr_pointer_triggers", zox_tst_xr_stick_setup, 1);
    zox_tst_add("xr_menus_actionbar", zox_tst_xr_game_windows_ready, zox_tst_xr_game_windows_check, 120);
    zox_tst_set_setup("xr_menus_actionbar", zox_tst_xr_menus_actionbar_setup, 1);
    zox_tst_add("xr_one_window", zox_tst_xr_game_windows_ready, zox_tst_xr_game_windows_check, 120);
    zox_tst_set_setup("xr_one_window", zox_tst_xr_one_window_setup, 1);
    zox_tst_add("xr_one_window_closed", zox_tst_xr_game_windows_ready, zox_tst_xr_game_windows_check, 120);
    zox_tst_set_setup("xr_one_window_closed", zox_tst_xr_one_window_closed_setup, 1);
}
