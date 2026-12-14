// tst: xr_terminal, in a game on the simulator (3D huds) backquote opens the terminal as a 3D window ahead of the head,
//  /toggle face-view submitted by Enter turns the face view on (render_face_view), backquote again hides it
//  - run: bash bsh/tst.sh xr_terminal
int zox_tst_xr_terminal_step = 0;
entity zox_tst_xr_terminal_key = 0;
entity zox_tst_xr_terminal_enter = 0;
entity zox_tst_xr_terminal_panel = 0;
byte zox_tst_xr_terminal_old = 0;

static entity zox_tst_xr_terminal_keyboard(ecs* world) {
    entity keyboard = zox_get_child_by_id(world, zox_players[0], zox_id(Keyboard));
    if (!keyboard) {
        keyboard = spawn_keyboard(world, prefab_keyboard);
        zox_set_parent_non_fragment(world, keyboard, zox_players[0]);
    }
    return keyboard;
}

static entity zox_tst_xr_terminal_setting(ecs* world) {
    return zox_get_child_by_id(world, main_app, zox_id(SettingFaceView));
}

byte zox_tst_xr_terminal_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
        return 0;
    }
    const entity canvas = zox_get_link(world, zox_players[0], CanvasLink);
    const entity panel = zox_get_child_by_id(world, canvas, zox_id(MenuTerminal));
    const entity setting = zox_tst_xr_terminal_setting(world);
    zox_tst_progress(zox_tst_xr_terminal_step);
    switch (zox_tst_xr_terminal_step) {
        case 0: {
            const entity keyboard = zox_tst_xr_terminal_keyboard(world);
            zox_tst_xr_terminal_key = keyboard_get_key(world, keyboard, zox_key_back_quote);
            zox_tst_xr_terminal_enter = keyboard_get_key(world, keyboard, zox_key_enter);
            if (!zox_tst_xr_terminal_key || !zox_tst_xr_terminal_enter || !setting) {
                return 0;
            }
            keyboard_set_key(world, zox_tst_xr_terminal_key, 1);
            zox_tst_xr_terminal_step++;
            return 0;
        }
        case 1: {
            zox_tst_waiting = "backquote to open the terminal";
            const entity field = panel ? zox_get_child_by_id(world, panel, zox_id(TextInput)) : 0;
            if (!field) {
                return 0;
            }
            keyboard_set_key(world, zox_tst_xr_terminal_key, 0);
            zox_tst_xr_terminal_panel = panel;
            zox_tst_xr_terminal_old = zox_getv(setting, SettingByte);
            input_field_set_focus(world, field);
            input_field_set_value(world, field, "/toggle face-view");
            keyboard_set_key(world, zox_tst_xr_terminal_enter, 1);   // Enter submits the focused field
            zox_tst_xr_terminal_step++;
            return 0;
        }
        case 2:
            zox_tst_waiting = "the toggle submitted";
            if (zox_getv(setting, SettingByte) == zox_tst_xr_terminal_old) {
                return 0;
            }
            keyboard_set_key(world, zox_tst_xr_terminal_enter, 0);
            keyboard_set_key(world, zox_tst_xr_terminal_key, 1);
            zox_tst_xr_terminal_step++;
            return 0;
        default:
            zox_tst_waiting = "backquote to close the terminal";
            keyboard_set_key(world, zox_tst_xr_terminal_key, 0);
            return zox_getv(panel, Invisible);
    }
}

void zox_tst_xr_terminal_check(ecs* world) {
    const entity panel = zox_tst_xr_terminal_panel;
    const entity setting = zox_tst_xr_terminal_setting(world);
    zox_tst_check(zox_valid(panel) && zox_has(panel, Canvas3) && zox_has(panel, Window),
        "the terminal didn't open as a 3D window");
    zox_tst_check(zox_valid(panel) && zox_get_child_by_id(world, panel, zox_id(TerminalLog)),
        "the 3D terminal has no log");
    zox_tst_check(setting && zox_getv(setting, SettingByte) == !zox_tst_xr_terminal_old,
        "/toggle face-view didn't flip the setting");
    zox_tst_check(render_face_view == !zox_tst_xr_terminal_old, "/toggle face-view didn't switch the face view");
    zox_tst_check(zox_valid(panel) && zox_getv(panel, Invisible), "backquote didn't close the 3D terminal");
    if (setting) {
        zox_setv(setting, SettingByte, zox_tst_xr_terminal_old);
    }
}

void zox_tsts_xr_terminal(ecs* world) {
    zox_tst_add("xr_terminal", zox_tst_xr_terminal_ready, zox_tst_xr_terminal_check, 120);
    zox_tst_set_setup("xr_terminal", zox_tst_xr_sim_setup, 1);
}
