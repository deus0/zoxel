// tst: input_bindings, what each gameplay binding does (doc/engine/inputs.md): its key, button, stick or pointer set,
//  its reader run, the character's, camera's or player's state checked against today's numbers
//  - in the void, first person, every device the player's: the keyboard, mouse and touchscreen it booted with, and a
//    gamepad of the test's; one binding at a time, let go and the state put back after it
//  - not here: the ui's bindings (tst navigator_grid, navigator_inventory, touch_actions, xr_menu), F10 and F11 (they
//    change the window)
//  - run: bash bsh/tst.sh input_bindings
static entity zox_tst_ib_keyboard;
static entity zox_tst_ib_mouse;
static entity zox_tst_ib_touch;
static entity zox_tst_ib_pad;

#define zox_tst_ib_near(a, b) (fabsf((a) - (b)) < 0.001f)

static entity zox_tst_ib_button(ecs* world, byte type) {
    iter it = zox_children(world, zox_tst_ib_pad);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], ZeviceButton) && zox_getv(it.entities[i], DeviceButtonType) == type) {
                const entity e = it.entities[i];
                zox_children_end(it);
                return e;
            }
        }
    }
    return 0;
}

static entity zox_tst_ib_stick(ecs* world, entity device, byte type) {
    iter it = zox_children(world, device);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], ZeviceStick) && zox_getv(it.entities[i], DeviceButtonType) == type) {
                const entity e = it.entities[i];
                zox_children_end(it);
                return e;
            }
        }
    }
    return 0;
}

static entity zox_tst_ib_finger(ecs* world, byte type) {
    iter it = zox_children(world, zox_tst_ib_touch);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], Finger) && zox_getv(it.entities[i], DeviceButtonType) == type) {
                const entity e = it.entities[i];
                zox_children_end(it);
                return e;
            }
        }
    }
    return 0;
}

// a reader run as in a frame: the player's actions filled, its changes deferred, then merged
static void zox_tst_ib_run(ecs* world, entity reader) {
    zox_run(world, zox_id(input_actions_system));
    zox_defer_begin();
    zox_run(world, reader);
    zox_defer_end();
}

// a key or a button pressed as the reader runs, then let go
static void zox_tst_ib_press(ecs* world, entity zevice, entity reader) {
    zox_tst_check(zox_valid(zevice), "a key or button isn't there");
    zox_setm(zevice, ZeviceButton, process_input_button(0, 1));
    zox_tst_ib_run(world, reader);
    zox_setm(zevice, ZeviceButton, 0);
}

static void zox_tst_ib_key(ecs* world, byte key, entity reader) {
    zox_tst_ib_press(world, keyboard_get_key(world, zox_tst_ib_keyboard, key), reader);
}

static void zox_tst_ib_pad_button(ecs* world, byte type, entity reader) {
    zox_tst_ib_press(world, zox_tst_ib_button(world, type), reader);
}

static void zox_tst_ib_push(ecs* world, entity stick, float2 value, entity reader) {
    zox_setm(stick, ZeviceStick, value);
    zox_tst_ib_run(world, reader);
    zox_setm(stick, ZeviceStick, float2_zero);
}

// a pointer (the mouse's, a finger) moved as the reader runs
static void zox_tst_ib_drag(ecs* world, entity pointer, int2 delta, entity reader) {
    zox_setm(pointer, ZevicePointerDelta, delta);
    zox_tst_ib_run(world, reader);
    zox_setm(pointer, ZevicePointerDelta, int2_zero);
}

static void zox_tst_ib_wheel(ecs* world, int notches, entity reader) {
    zox_setm(zox_tst_ib_mouse, ZeviceWheel, ((int2) { 0, notches }));
    zox_tst_ib_run(world, reader);
    zox_setm(zox_tst_ib_mouse, ZeviceWheel, int2_zero);
}

// the action a press made, beside what its reader did with it
static void zox_tst_ib_did(ecs* world, const char* name, entity action) {
    zox_tst_check(devices_get_pressed_this_frame(get_input_button(world, dbg_player, action)), "%s didn't press its action", name);
}

static void zox_tst_ib_pushed(ecs* world, const char* name, entity action, float x, float y) {
    const float2 push = zox_getv(get_input_action(world, dbg_player, action), ZeviceStick);
    zox_tst_check(zox_tst_ib_near(push.x, x) && zox_tst_ib_near(push.y, y), "%s pushed its action [%.2f %.2f], expected [%.2f %.2f]",
        name, push.x, push.y, x, y);
}

// move, in its character's own frame: x its side (its left positive), z ahead
static void zox_tst_ib_moved(ecs* world, entity character, const char* name, float x, float z) {
    const float3 move = float4_rotate_float3(float4_inverse(zox_getv(character, Rotation3D)), zox_getv(character, MoveDirection));
    zox_tst_check(zox_tst_ib_near(move.x, x) && zox_tst_ib_near(move.z, z), "%s moved [%.3f %.3f], expected [%.3f %.3f]",
        name, move.x, move.z, x, z);
}

static void zox_tst_ib_check_move(ecs* world, entity character) {
    const entity reader = zox_id(player3d_move_system);
    const byte keys[] = { zox_key_w, zox_key_s, zox_key_a, zox_key_d };
    const float2 moves[] = { { 0, 1 }, { 0, -1 }, { 1, 0 }, { -1, 0 } };
    const char* names[] = { "W", "S", "A", "D" };
    for (int i = 0; i < 4; i++) {
        zox_tst_ib_key(world, keys[i], reader);
        zox_tst_ib_moved(world, character, names[i], moves[i].x, moves[i].y);
        zox_tst_ib_pushed(world, names[i], zox_id(ActionMove), moves[i].x, moves[i].y);
    }
    zox_tst_ib_push(world, zox_tst_ib_stick(world, zox_tst_ib_pad, zox_device_stick_left), (float2) { 0.5f, 0.75f }, reader);
    zox_tst_ib_moved(world, character, "the left stick", 0.5f, 0.75f);
    zox_tst_ib_pushed(world, "the left stick", zox_id(ActionMove), 0.5f, 0.75f);
    zox_tst_ib_push(world, zox_tst_ib_stick(world, zox_tst_ib_pad, zox_device_stick_right), (float2) { 0.5f, 0.75f }, reader);
    zox_tst_ib_moved(world, character, "the right stick", 0, 0);
    zox_tst_ib_pushed(world, "the right stick", zox_id(ActionMove), 0, 0);
    zox_tst_ib_pushed(world, "the right stick", zox_id(ActionLook), 0.5f, 0.75f);
    zox_tst_ib_push(world, zox_tst_ib_stick(world, zox_tst_ib_touch, zox_device_stick_left), (float2) { -0.5f, 0.25f }, reader);
    zox_tst_ib_moved(world, character, "the touch joystick", -0.5f, 0.25f);
    zox_tst_ib_pushed(world, "the touch joystick", zox_id(ActionMove), -0.5f, 0.25f);
    // run
    zox_tst_ib_key(world, zox_key_left_shift, reader);
    zox_tst_check(zox_has(character, Running), "shift didn't run");
    zox_tst_ib_did(world, "shift", zox_id(ActionRun));
    zox_tst_ib_run(world, reader);
    zox_tst_check(!zox_has(character, Running), "shift let go, it still runs");
    zox_tst_ib_pad_button(world, zox_btn_x, reader);
    zox_tst_check(zox_has(character, Running), "X didn't run");
    zox_tst_ib_did(world, "X", zox_id(ActionRun));
    zox_tst_ib_run(world, reader);
    // crouch: a key holds it (1), the left stick pushed in toggles it (2)
    const entity skeleton = get_skeleton(world, character);
    zox_tst_ib_key(world, zox_key_left_control, reader);
    zox_tst_check(zox_getv(skeleton, CrouchState) == 1, "left control: CrouchState [%i]", zox_getv(skeleton, CrouchState));
    zox_tst_ib_did(world, "left control", zox_id(ActionCrouch));
    zox_tst_ib_run(world, reader);
    zox_tst_check(!zox_getv(skeleton, CrouchState), "left control let go, it still crouches");
    zox_tst_ib_pad_button(world, zox_btn_left_stick_push, reader);
    zox_tst_check(zox_getv(skeleton, CrouchState) == 2, "L3: CrouchState [%i]", zox_getv(skeleton, CrouchState));
    zox_tst_ib_did(world, "L3", zox_id(ActionCrouchToggle));
    zox_tst_ib_pad_button(world, zox_btn_left_stick_push, reader);
    zox_tst_check(!zox_getv(skeleton, CrouchState), "L3 again, it still crouches");
}

static byte zox_tst_ib_jumped(ecs* world, entity character) {
    const byte jumped = zox_getv(character, JumpState) == jump_state_trigger;
    zox_setm(character, JumpState, 0);
    zox_setm(character, JumpPressed, 0);    // a press is kept a moment, not into the next check
    return jumped;
}

static void zox_tst_ib_check_jump(ecs* world, entity character) {
    const entity reader = zox_id(player3d_jump_system);
    const byte can_jump = zox_getv(character, CanJump);
    zox_setm(character, JumpState, 0);
    zox_setm(character, CanJump, 1);
    zox_tst_ib_run(world, reader);
    zox_tst_check(!zox_tst_ib_jumped(world, character), "it jumped with nothing held");
    zox_tst_ib_key(world, zox_key_space, reader);
    zox_tst_check(zox_tst_ib_jumped(world, character), "space didn't jump");
    zox_tst_ib_did(world, "space", zox_id(ActionJump));
    zox_tst_ib_pad_button(world, zox_btn_a, reader);
    zox_tst_check(zox_tst_ib_jumped(world, character), "A didn't jump");
    zox_tst_ib_did(world, "A", zox_id(ActionJump));
    // held, it goes on (swimming, a hop as it lands)
    const entity space = keyboard_get_key(world, zox_tst_ib_keyboard, zox_key_space);
    zox_setm(space, ZeviceButton, process_input_button(process_input_button(0, 1), 1));
    zox_tst_ib_run(world, reader);
    zox_setm(space, ZeviceButton, 0);
    zox_tst_check(zox_tst_ib_jumped(world, character), "space held didn't jump");
    zox_setm(character, CanJump, 0);
    zox_tst_ib_key(world, zox_key_space, reader);
    zox_tst_check(!zox_tst_ib_jumped(world, character), "space jumped in the air");
    zox_setm(character, CanJump, can_jump);
}

static void zox_tst_ib_check_fly(ecs* world, entity character) {
    const entity reader = zox_id(player_fly_system);
    const byte keys[] = { zox_key_e, zox_key_q };
    zox_setm(character, FlyMode, 1);
    for (int i = 0; i < 2; i++) {
        zox_setm(character, Acceleration3D, float3_zero);
        zox_tst_ib_key(world, keys[i], reader);
        zox_tst_ib_did(world, i ? "Q" : "E", i ? zox_id(ActionSink) : zox_id(ActionRise));
        const float up = zox_getv(character, Acceleration3D).y;
        zox_tst_check(zox_tst_ib_near(up, i ? -5.2f : 5.2f), "%s flying pushed [%.2f] up", i ? "Q" : "E", up);
    }
    zox_setm(character, Acceleration3D, float3_zero);
    zox_setm(character, FlyMode, 0);
}

static void zox_tst_ib_triggered(ecs* world, entity character, const char* name, byte a, byte b) {
    zox_tst_check((zox_getv(character, TriggerActionA) == 1) == a && (zox_getv(character, TriggerActionB) == 1) == b,
        "%s: TriggerActionA [%i] B [%i], expected [%i %i]", name, zox_getv(character, TriggerActionA),
        zox_getv(character, TriggerActionB), a, b);
    zox_setm(character, TriggerActionA, 0);
    zox_setm(character, TriggerActionB, 0);
}

static void zox_tst_ib_check_triggers(ecs* world, entity character) {
    const entity reader = zox_id(player3d_trigger_system);
    zox_setm(character, TriggerActionA, 0);
    zox_setm(character, TriggerActionB, 0);
    zox_setm(zox_tst_ib_mouse, ZevicePointer, process_input_button(0, 1));
    zox_tst_ib_run(world, reader);
    zox_setm(zox_tst_ib_mouse, ZevicePointer, 0);
    zox_tst_ib_triggered(world, character, "the left button", 1, 0);
    zox_tst_ib_did(world, "the left button", zox_id(ActionPrimary));
    zox_setm(zox_tst_ib_mouse, ZevicePointerRight, process_input_button(0, 1));
    zox_tst_ib_run(world, reader);
    zox_setm(zox_tst_ib_mouse, ZevicePointerRight, 0);
    zox_tst_ib_triggered(world, character, "the right button", 0, 1);
    zox_tst_ib_did(world, "the right button", zox_id(ActionUse));
    zox_tst_ib_pad_button(world, zox_btn_rt, reader);
    zox_tst_ib_triggered(world, character, "RT", 1, 0);
    zox_tst_ib_did(world, "RT", zox_id(ActionPrimary));
    zox_tst_ib_pad_button(world, zox_btn_lt, reader);
    zox_tst_ib_triggered(world, character, "LT", 0, 1);
    zox_tst_ib_did(world, "LT", zox_id(ActionUse));
    // touch: its buttons set the character's state themselves
    zox_setm(zox_tst_ib_finger(world, 1), ZevicePointer, process_input_button(0, 1));
    zox_tst_ib_run(world, reader);
    zox_setm(zox_tst_ib_finger(world, 1), ZevicePointer, 0);
    zox_tst_ib_triggered(world, character, "a finger", 0, 0);
    button_event_attack(world, (ClickEventData) { .clicker = dbg_player });
    zox_tst_ib_triggered(world, character, "the attack button", 1, 0);
    button_event_speak(world, (ClickEventData) { .clicker = dbg_player });
    zox_tst_ib_triggered(world, character, "the speak button", 0, 1);
}

static void zox_tst_ib_stepped(ecs* world, entity character, const char* name, byte expected) {
    zox_tst_check(zox_getv(character, ActionIndex) == expected, "%s: action [%i], expected [%i]", name,
        zox_getv(character, ActionIndex), expected);
    set_player_action(world, dbg_player, 5);
}

static void zox_tst_ib_check_actions(ecs* world, entity character) {
    const entity reader = zox_id(actions_shortcut_system);
    const entity mouse = zox_get_parent(world, zox_tst_ib_mouse);
    set_player_action(world, dbg_player, 5);
    zox_tst_ib_pad_button(world, zox_btn_lb, reader);
    zox_tst_ib_stepped(world, character, "LB", 4);
    zox_tst_ib_pad_button(world, zox_btn_rb, reader);
    zox_tst_ib_stepped(world, character, "RB", 6);
    zox_tst_ib_pad_button(world, zox_btn_dpad_left, reader);
    zox_tst_ib_stepped(world, character, "dpad left", 4);
    zox_tst_ib_pad_button(world, zox_btn_dpad_right, reader);
    zox_tst_ib_stepped(world, character, "dpad right", 6);
    zox_setm(mouse, MouseLock, 1);
    zox_tst_ib_wheel(world, 1, reader);
    zox_tst_ib_stepped(world, character, "the wheel up", 6);
    zox_tst_ib_wheel(world, -1, reader);
    zox_tst_ib_stepped(world, character, "the wheel down", 4);
    zox_setm(mouse, MouseLock, 0);
    zox_tst_ib_wheel(world, 1, reader);
    zox_tst_ib_stepped(world, character, "the wheel, the mouse unlocked", 5);
    for (byte i = 0; i < 10; i++) {
        zox_tst_ib_key(world, i == 9 ? zox_key_0 : zox_key_1 + i, reader);
        zox_tst_ib_stepped(world, character, "a digit", i);
    }
}

// radians its character turned about its up since before
static float zox_tst_ib_turned(ecs* world, entity character, float4 before) {
    const float4 turn = quaternion_rotate(float4_inverse(before), zox_getv(character, Rotation3D));
    zox_setm(character, Rotation3D, before);
    return 2 * atan2f(turn.y, turn.w);
}

static void zox_tst_ib_check_look(ecs* world, entity character) {
    const entity reader = zox_id(player3_rotate_system);
    const byte physics_turn = player_physics_turn;
    const float4 before = zox_getv(character, Rotation3D);
    const entity camera = zox_get_link(world, dbg_player, CameraLink);
    const entity finger = zox_tst_ib_finger(world, zox_device_stick_right);
    player_physics_turn = 0;    // turned at once
    zox_tst_ib_drag(world, zox_tst_ib_mouse, (int2) { 10, 0 }, reader);
    float turned = zox_tst_ib_turned(world, character, before);
    zox_tst_check(zox_tst_ib_near(turned, -0.032f), "the mouse right 10 pixels turned [%.4f]", turned);
    zox_tst_ib_push(world, zox_tst_ib_stick(world, zox_tst_ib_pad, zox_device_stick_right), (float2) { 0.5f, 0 }, reader);
    turned = zox_tst_ib_turned(world, character, before);
    zox_tst_check(zox_tst_ib_near(turned, 0.02f), "the right stick half left turned [%.4f]", turned);
    zox_tst_ib_push(world, zox_tst_ib_stick(world, zox_tst_ib_touch, zox_device_stick_right), (float2) { 0.5f, 0 }, reader);
    turned = zox_tst_ib_turned(world, character, before);
    zox_tst_check(zox_tst_ib_near(turned, 0.02f), "the touch look joystick half left turned [%.4f]", turned);
    zox_add(zox_get_parent(world, zox_tst_ib_mouse), Disabled);     // a still mouse counts over a swipe
    zox_setm(finger, ZevicePointer, process_input_button(0, 1));
    zox_tst_ib_drag(world, finger, (int2) { 10, 0 }, reader);
    turned = zox_tst_ib_turned(world, character, before);
    zox_tst_check(zox_tst_ib_near(turned, -0.032f), "a right swipe of 10 pixels turned [%.4f]", turned);
    zox_add(finger, TouchLookBlocked);
    zox_tst_ib_drag(world, finger, (int2) { 10, 0 }, reader);
    turned = zox_tst_ib_turned(world, character, before);
    zox_tst_check(!turned, "a swipe begun on a ui turned [%.4f]", turned);
    zox_remove(finger, TouchLookBlocked);
    zox_remove(zox_get_parent(world, zox_tst_ib_mouse), Disabled);
    zox_setm(finger, ZevicePointer, 0);
    // up and down pitch the view
    const float4 level = zox_getv(camera, LocalRotation3D);
    zox_tst_ib_drag(world, zox_tst_ib_mouse, (int2) { 0, 10 }, reader);
    const float4 pitched = quaternion_rotate(float4_inverse(level), zox_getv(camera, LocalRotation3D));
    zox_tst_check(zox_tst_ib_near(fabsf(2 * atan2f(pitched.x, pitched.w)), 0.032f), "the mouse up 10 pixels pitched [%.4f]",
        2 * atan2f(pitched.x, pitched.w));
    zox_setm(camera, LocalRotation3D, level);
    player_physics_turn = physics_turn;
}

static void zox_tst_ib_check_pause(ecs* world) {
    const entity reader = zox_id(player_pause_system);
    const byte state = zox_getv(local_game, GameState);
    const byte target = zox_getv(local_game, GameStateTarget);
    const entity presses[] = {
        keyboard_get_key(world, zox_tst_ib_keyboard, zox_key_escape),
        keyboard_get_key(world, zox_tst_ib_keyboard, zox_key_enter),
        zox_tst_ib_button(world, zox_btn_start),
    };
    zox_setm(dbg_player, PlayerStateDirty, 0);
    for (int i = 0; i < 3; i++) {
        zox_setm(local_game, GameState, zox_game_state_playing);
        zox_setm(local_game, GameStateTarget, zox_game_state_playing);
        zox_tst_ib_press(world, presses[i], reader);
        zox_tst_check(zox_getv(local_game, GameStateTarget) == zox_game_state_paused, "press [%i] didn't pause the game", i);
        zox_setm(local_game, GameState, zox_game_state_paused);
        zox_tst_ib_press(world, presses[i], reader);
        zox_tst_check(zox_getv(local_game, GameStateTarget) == zox_game_state_playing, "press [%i] didn't play on", i);
    }
    // the touch button
    zox_setm(local_game, GameState, zox_game_state_playing);
    button_event_pause_game(world, (ClickEventData) { .clicker = dbg_player });
    zox_tst_check(zox_getv(local_game, GameStateTarget) == zox_game_state_paused, "the touch button didn't pause");
    zox_setm(local_game, GameStateTarget, zox_game_state_playing);
    // the player's own menus, the game going on: opened playing, closed by the same press in them
    const byte states[] = { zox_player_state_playing, zox_player_state_paused };
    const byte nexts[] = { zox_player_state_pause_begin, zox_player_state_resume_begin };
    for (int i = 0; i < 4; i++) {
        zox_setv(dbg_player, PlayerState, states[i / 2]);
        zox_setm(dbg_player, PlayerStateDirty, 0);
        if (i % 2) {
            zox_tst_ib_key(world, zox_key_r, reader);
        } else {
            zox_remove(zox_tst_ib_button(world, zox_btn_y), Disabled);   // off till it's let go, after a state change
            zox_tst_ib_pad_button(world, zox_btn_y, reader);
        }
        zox_tst_check(zox_getv(dbg_player, PlayerState) == nexts[i / 2], "%s in state [%i] gave [%i]", i % 2 ? "R" : "Y",
            states[i / 2], zox_getv(dbg_player, PlayerState));
    }
    zox_setv(dbg_player, PlayerState, zox_player_state_playing);
    zox_setm(dbg_player, PlayerStateDirty, 0);
    zox_setm(local_game, GameState, state);
    zox_setm(local_game, GameStateTarget, target);
}

// talking, escape leaves the dialogue and the game plays on; enter and start are its choices' to press
static void zox_tst_ib_check_dialogue(ecs* world, entity character) {
    const entity reader = zox_id(player_pause_system);
    const entity process = zox_new();
    zox_setv(process, NodeExit, 0);
    zox_link(world, character, DialogueProcess, process);
    zox_setm(dbg_player, PlayerStateDirty, 0);
    zox_setm(local_game, GameState, zox_game_state_playing);
    zox_setm(local_game, GameStateTarget, zox_game_state_playing);
    zox_setv(dbg_player, PlayerState, zox_player_state_dialogue_active);
    zox_tst_ib_key(world, zox_key_enter, reader);
    zox_tst_ib_pad_button(world, zox_btn_start, reader);
    zox_tst_check(!zox_getv(process, NodeExit), "enter or start left the dialogue");
    zox_tst_ib_key(world, zox_key_escape, reader);
    zox_tst_check(zox_getv(process, NodeExit), "escape didn't leave the dialogue");
    zox_tst_check(zox_getv(local_game, GameStateTarget) == zox_game_state_playing, "the game was paused talking");
    zox_delete(process);
    zox_setv(dbg_player, PlayerState, zox_player_state_playing);
    zox_tst_ib_key(world, zox_key_escape, reader);
    zox_tst_check(zox_getv(local_game, GameStateTarget) == zox_game_state_paused, "the dialogue left, escape didn't pause");
    zox_setm(local_game, GameStateTarget, zox_game_state_playing);
}

// the terminal open: its keys are its own, a gamepad's still play
static void zox_tst_ib_check_terminal(ecs* world, entity character) {
    const entity canvas = zox_get_link(world, dbg_player, CanvasLink);
    const byte can_jump = zox_getv(character, CanJump);
    zox_setm(character, JumpState, 0);
    zox_setm(character, CanJump, 1);
    zox_tst_ib_key(world, zox_key_back_quote, zox_id(player_terminal_system));
    zox_tst_check(zox_valid(zox_get_child_by_id(world, canvas, zox_id(MenuTerminal))), "backquote didn't open the terminal");
    zox_tst_ib_key(world, zox_key_space, zox_id(player3d_jump_system));
    zox_tst_check(!zox_tst_ib_jumped(world, character), "space jumped with the terminal open");
    zox_tst_check(!get_input_button(world, dbg_player, zox_id(ActionJump)), "space pressed its action with the terminal open");
    zox_tst_ib_key(world, zox_key_w, zox_id(player3d_move_system));
    zox_tst_ib_moved(world, character, "W with the terminal open", 0, 0);
    zox_tst_ib_key(world, zox_key_3, zox_id(actions_shortcut_system));
    zox_tst_ib_stepped(world, character, "3 with the terminal open", 5);
    zox_tst_ib_pad_button(world, zox_btn_a, zox_id(player3d_jump_system));
    zox_tst_check(zox_tst_ib_jumped(world, character), "A didn't jump with the terminal open");
    zox_tst_ib_key(world, zox_key_escape, zox_id(player_terminal_system));
    zox_tst_check(zox_has(zox_get_child_by_id(world, canvas, zox_id(MenuTerminal)), Invisible), "escape didn't close the terminal");
    zox_tst_ib_run(world, zox_id(player_terminal_system));      // the frame after
    zox_tst_ib_key(world, zox_key_space, zox_id(player3d_jump_system));
    zox_tst_check(zox_tst_ib_jumped(world, character), "space didn't jump, the terminal closed");
    zox_setm(character, CanJump, can_jump);
}

// a 2D game's player: its character alone, the player's for this
static void zox_tst_ib_check_move2(ecs* world, entity character) {
    const entity reader = zox_id(controller2_move_system);
    const entity body = zox_new();
    const double delta_time = zox_delta_time;
    zox_delta_time = 0.01;              // under its top speed after a frame
    zox_add(zox_tst_ib_touch, Disabled);    // the last stick counts, its own is still
    zox_add(body, Character2D);
    zox_setv(body, Velocity2D, float2_zero);
    zox_setv(body, Acceleration2D, float2_zero);
    zox_setv(body, Rotation2, 0);       // facing right
    zox_setv(body, Torque2D, 0);
    zox_setv(body, Alpha2D, 0);
    zox_setv(body, FlipX, 0);
    zox_add(dbg_player, Player2);
    zox_set_link(world, dbg_player, CharacterLink, body);
    zox_tst_ib_key(world, zox_key_d, reader);
    const float2 walked = zox_getv(body, Acceleration2D);
    zox_tst_check(walked.x > 0 && !walked.y, "D pushed a 2D character [%.2f %.2f]", walked.x, walked.y);
    zox_tst_check(!zox_getv(body, Alpha2D), "D turned a 2D character facing right [%.2f]", zox_getv(body, Alpha2D));
    zox_setm(body, Acceleration2D, float2_zero);
    zox_tst_ib_push(world, zox_tst_ib_stick(world, zox_tst_ib_pad, zox_device_stick_left), (float2) { 0, 1 }, reader);
    zox_tst_check(zox_getv(body, Acceleration2D).y > 0, "the stick pushed a 2D character [%.2f] up", zox_getv(body, Acceleration2D).y);
    zox_tst_check(zox_getv(body, Alpha2D) < 0, "the stick up turned a 2D character [%.2f], not left to face up", zox_getv(body, Alpha2D));
    const entity runs[] = {
        keyboard_get_key(world, zox_tst_ib_keyboard, zox_key_left_shift),
        zox_tst_ib_button(world, zox_btn_x),
    };
    for (int i = 0; i < 2; i++) {
        zox_setm(body, Acceleration2D, float2_zero);
        zox_setm(runs[i], ZeviceButton, process_input_button(0, 1));
        zox_tst_ib_key(world, zox_key_d, reader);
        zox_setm(runs[i], ZeviceButton, 0);
        zox_tst_check(zox_getv(body, Acceleration2D).x > walked.x * 1.1f, "run [%i] pushed a 2D character [%.2f], walking [%.2f]",
            i, zox_getv(body, Acceleration2D).x, walked.x);
    }
    // a platformer's: its picture flips instead
    zox_setv(body, Gravity2D, ((float2) { 0, -1 }));
    zox_setv(body, Grounded, ground_state_air);
    zox_tst_ib_key(world, zox_key_a, reader);
    zox_tst_check(zox_getv(body, FlipX), "A didn't flip a 2D character left");
    zox_tst_ib_key(world, zox_key_d, reader);
    zox_tst_check(!zox_getv(body, FlipX), "D didn't flip a 2D character back right");
    zox_remove(dbg_player, Player2);
    zox_set_link(world, dbg_player, CharacterLink, character);
    zox_delete(body);
    zox_delta_time = delta_time;
    zox_remove(zox_tst_ib_touch, Disabled);
}

// last: they take the camera off its character's head
static void zox_tst_ib_check_camera(ecs* world, entity character) {
    const entity camera = zox_get_link(world, dbg_player, CameraLink);
    const entity mouse = zox_get_parent(world, zox_tst_ib_mouse);
    // the free camera, F1 in and out
    zox_tst_ib_key(world, zox_key_F1, zox_id(free_roam_toggle_system));
    zox_tst_check(zox_getv(camera, CameraState) == zox_camera_state_free && zox_has(camera, CanRoam), "F1 didn't free the camera");
    // the right button roams it, the mouse locked
    zox_setm(zox_tst_ib_mouse, ZevicePointerRight, process_input_button(0, 1));
    zox_tst_ib_run(world, zox_id(free_camera_toggle_system));
    zox_setm(zox_tst_ib_mouse, ZevicePointerRight, 0);
    zox_tst_check(zox_has(camera, Roaming) && zox_getv(mouse, MouseLock), "the right button didn't roam");
    zox_setm(camera, Rotation3D, quaternion_identity);
    const byte keys[] = { zox_key_w, zox_key_s, zox_key_a, zox_key_d, zox_key_e, zox_key_q };
    const float3 ways[] = { { 0, 0, -1 }, { 0, 0, 1 }, { -1, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 } };
    for (int i = 0; i < 6; i++) {
        zox_setm(camera, Position3D, float3_zero);
        zox_tst_ib_key(world, keys[i], zox_id(free_camera_move_system));
        const float3 flown = zox_getv(camera, Position3D);
        zox_tst_check(float3_length(flown) > 0 && float3_dot(float3_normalize(flown), ways[i]) > 0.999f,
            "free camera key [%i] flew it [%.4f %.4f %.4f]", i, flown.x, flown.y, flown.z);
    }
    const float3 euler = zox_getv(camera, Euler);
    zox_tst_ib_drag(world, zox_tst_ib_mouse, (int2) { 10, 0 }, zox_id(free_camera_rotate_system));
    zox_tst_check(zox_getv(camera, Euler).y < euler.y, "the mouse right didn't turn the free camera");
    zox_tst_ib_key(world, zox_key_F1, zox_id(free_roam_toggle_system));
    zox_tst_check(zox_getv(camera, CameraState) == zox_camera_state_first_person && !zox_has(camera, Roaming),
        "F1 didn't put the camera back");
    zox_set_parent(world, camera, zox_get_link(world, get_skeleton(world, character), HeadBoneLink));
    // third person (F2 and R3 are the game's: tst camera_mode_presses)
    zox_defer_begin();
    set_player_camera_mode(world, dbg_player, zox_camera_state_third_person);
    zox_defer_end();
    zox_tst_check(zox_getv(camera, CameraState) == zox_camera_state_third_person, "third person: camera state [%i]", zox_getv(camera, CameraState));
    // the wheel zooms the orbit camera, up closer
    const float distance = zox_getv(camera, OrbitDistance);
    zox_tst_ib_wheel(world, 1, zox_id(orbit_camera_system));
    zox_tst_check(zox_tst_ib_near(zox_getv(camera, OrbitDistance), distance - 0.8f), "the wheel zoomed from [%.2f] to [%.2f]",
        distance, zox_getv(camera, OrbitDistance));
    const float yaw = zox_getv(camera, Euler).y;
    zox_tst_ib_drag(world, zox_tst_ib_mouse, (int2) { 10, 0 }, zox_id(orbit_camera_system));
    zox_tst_check(zox_tst_ib_near(zox_getv(camera, Euler).y, yaw - 0.04f), "the mouse right turned the orbit camera [%.4f]",
        zox_getv(camera, Euler).y - yaw);
}

static byte zox_tst_input_bindings_ready(ecs* world) {
    static byte spawned;
    if (!zox_tst_void_player_ready(world)) {
        return 0;
    }
    if (!spawned) {
        spawned = 1;
        // a scripted pad's (SDL would close a real one's, tst/navigator.c), and what it has no button for
        zox_tst_ib_pad = zox_tst_spawn_pad(world, dbg_player);
        const byte buttons[] = { zox_btn_x, zox_btn_left_stick_push, zox_btn_right_stick_push, zox_btn_dpad_left, zox_btn_dpad_right };
        for (uint i = 0; i < sizeof(buttons); i++) {
            spawn_device_button(world, prefab_zevice_button, zox_tst_ib_pad, buttons[i], buttons[i]);
        }
        spawn_zevice_stick(world, zox_tst_ib_pad, zox_device_stick_right, zox_device_stick_right);
        spawn_menu_actions(world, dbg_player);
        return 0;
    }
    zox_tst_waiting = "the player's devices and its actionbar";
    const entity menu = zox_get_child_by_id(world, zox_get_link(world, dbg_player, CanvasLink), zox_id(MenuActions));
    zox_tst_ib_keyboard = zox_get_child_by_id(world, dbg_player, zox_id(Keyboard));
    zox_tst_ib_touch = zox_get_child_by_id(world, dbg_player, zox_id(Touchscreen));
    const entity mouse = zox_get_child_by_id(world, dbg_player, zox_id(Mouse));
    zox_tst_ib_mouse = mouse ? zox_get_child_by_id(world, mouse, zox_id(ZevicePointer)) : 0;
    return zox_valid(menu) && zox_valid(get_window_grid(world, menu)) && zox_valid(zox_tst_ib_keyboard) &&
        zox_valid(zox_tst_ib_touch) && zox_valid(zox_tst_ib_mouse);
}

static void zox_tst_input_bindings_check(ecs* world) {
    const entity character = zox_get_link(world, dbg_player, CharacterLink);
    // every device on, in the keyboard's mode, for all its bindings in one go
    const entity devices[] = { zox_tst_ib_keyboard, zox_tst_ib_touch, zox_tst_ib_pad, zox_get_parent(world, zox_tst_ib_mouse) };
    zox_defer_begin();
    for (int i = 0; i < 4; i++) {
        zox_remove(devices[i], Disabled);
        iter it = zox_children(world, devices[i]);
        while (zox_children_next(it)) {
            for (int j = 0; j < it.count; j++) {
                if (zox_has(it.entities[j], Finger)) {
                    zox_remove(it.entities[j], Disabled);
                }
            }
        }
    }
    zox_defer_end();
    zox_setm(dbg_player, DeviceMode, zox_device_mode_keyboardmouse);
    zox_remove(character, DisableMovement);     // as spawned: a game frees it once its terrain is there
    zox_tst_ib_check_move(world, character);
    zox_tst_ib_check_jump(world, character);
    zox_tst_ib_check_fly(world, character);
    zox_tst_ib_check_triggers(world, character);
    zox_tst_ib_check_actions(world, character);
    zox_tst_ib_check_look(world, character);
    zox_tst_ib_check_terminal(world, character);
    zox_tst_ib_check_move2(world, character);
    zox_tst_ib_check_pause(world);
    zox_tst_ib_check_dialogue(world, character);
    zox_tst_ib_check_camera(world, character);
}

static void zox_tsts_input_bindings(ecs* world) {
    (void) world;
    zox_tst_add("input_bindings", zox_tst_input_bindings_ready, zox_tst_input_bindings_check, 30);
    zox_tst_set_setup("input_bindings", zox_tst_void_setup, 1);
    zox_tst_set_app("input_bindings");
}
