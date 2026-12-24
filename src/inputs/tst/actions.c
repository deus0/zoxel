// tst: input_actions, an action filled from what's bound to it (fun/action.c), all by tags of the test's own
//  - a keyboard, a mouse and a gamepad of a bare entity: a key and a stick push an axis, a key and a mouse button press
//    a button, a wheel notch presses one while the mouse is locked, a digit gives its number
//  - two maps binding one key: the higher's action is pressed, the lower's not, till the higher is off; one that takes the
//    keyboard leaves none of it to the others, a gamepad still plays
//  - a Disabled device gives nothing, a key let go leaves the button to what else holds it
//  - run: bash bsh/tst.sh input_actions
zox_tag(TstActionAxis);
zox_tag(TstActionButton);
zox_tag(TstActionPick);
zox_tag(TstMap);
zox_tag(TstMapOver);
zox_tag(TstMapTakes);

static byte zox_tst_input_actions_ready(ecs* world) {
    return zox_alive(prefab_input_actions);
}

static void zox_tst_input_actions_axis(ecs* world, entity player, const char* name, float2 expected) {
    fill_input_actions(world, zox_get_child_by_id(world, player, zox_id(InputActions)));
    const float2 axis = zox_getv(get_input_action(world, player, zox_id(TstActionAxis)), ZeviceStick);
    zox_tst_check(axis.x == expected.x && axis.y == expected.y, "%s: the axis is [%.2f %.2f], expected [%.2f %.2f]",
        name, axis.x, axis.y, expected.x, expected.y);
}

static void zox_tst_input_actions_button(ecs* world, entity player, const char* name, byte pressed, byte this_frame, byte released) {
    fill_input_actions(world, zox_get_child_by_id(world, player, zox_id(InputActions)));
    const byte button = get_input_button(world, player, zox_id(TstActionButton));
    zox_tst_check(devices_get_pressed(button) == pressed && devices_get_pressed_this_frame(button) == this_frame &&
        devices_get_released_this_frame(button) == released, "%s: the button is [%i %i %i], expected [%i %i %i]", name,
        devices_get_pressed(button), devices_get_pressed_this_frame(button), devices_get_released_this_frame(button),
        pressed, this_frame, released);
}

static void zox_tst_input_actions_check(ecs* world) {
    const entity map = zox_id(TstMap);
    const entity player = zox_new();
    const entity keyboard = spawn_keyboard(world, prefab_keyboard);
    const entity mouse = spawn_mouse(world);
    const entity gamepad = spawn_gamepad_new(world, player);
    zox_set_parent(world, keyboard, player);
    zox_set_parent(world, mouse, player);
    zox_remove(keyboard, Disabled);
    zox_remove(mouse, Disabled);
    zox_remove(gamepad, Disabled);
    zox_link(world, spawn_input_actions(world, player), InputMapLinks, map);
    const entity pointer = zox_get_child_by_id(world, mouse, zox_id(ZevicePointer));
    const entity space = keyboard_get_key(world, keyboard, zox_key_space);
    const entity stick = zox_get_child_by_id(world, gamepad, zox_id(ZeviceStick));
    // the axis
    zox_tst_input_actions_axis(world, player, "nothing held", float2_zero);
    keyboard_set_key(world, keyboard_get_key(world, keyboard, zox_key_w), 1);
    zox_tst_input_actions_axis(world, player, "W", (float2) { 0, 1 });
    zox_setm(stick, ZeviceStick, ((float2) { 0.5f, 0.25f }));
    zox_tst_input_actions_axis(world, player, "W and the stick", (float2) { 0.5f, 1.25f });
    zox_add(keyboard, Disabled);
    zox_tst_input_actions_axis(world, player, "the stick, the keyboard disabled", (float2) { 0.5f, 0.25f });
    zox_remove(keyboard, Disabled);
    // the button
    keyboard_set_key(world, space, 1);
    const entity button = get_input_action(world, player, zox_id(TstActionButton));
    zox_tst_input_actions_button(world, player, "space pressed", 1, 1, 0);
    zox_tst_check(zox_has(button, KeyDown), "space pressed: its action has no KeyDown");
    zox_remove(button, KeyDown);      // as the frame's reset does
    keyboard_set_key(world, space, 1);
    zox_tst_input_actions_button(world, player, "space held", 1, 0, 0);
    zox_tst_check(!zox_has(button, KeyDown), "space held: its action's down again");
    zox_setm(pointer, ZevicePointer, process_input_button(process_input_button(0, 1), 1));
    keyboard_set_key(world, space, 0);
    zox_tst_input_actions_button(world, player, "space let go, the mouse button held", 1, 0, 0);
    zox_setm(pointer, ZevicePointer, process_input_button(zox_getv(pointer, ZevicePointer), 0));
    keyboard_set_key(world, space, 0);
    zox_tst_input_actions_button(world, player, "the mouse button let go", 0, 0, 1);
    zox_setm(pointer, ZevicePointer, 0);
    zox_setm(pointer, ZeviceWheel, ((int2) { 0, 1 }));
    zox_tst_input_actions_button(world, player, "a notch, the mouse unlocked", 0, 0, 0);
    zox_setm(mouse, MouseLock, 1);
    zox_tst_input_actions_button(world, player, "a notch", 1, 1, 0);
    zox_setm(pointer, ZeviceWheel, ((int2) { 0, -1 }));
    zox_tst_input_actions_button(world, player, "a notch the other way", 0, 0, 0);
    zox_setm(pointer, ZeviceWheel, int2_zero);
    // the number, on the frame it's pressed
    const entity three = keyboard_get_key(world, keyboard, zox_key_3);
    const entity pick = get_input_action(world, player, zox_id(TstActionPick));
    keyboard_set_key(world, three, 1);
    zox_tst_input_actions_button(world, player, "3, not bound to it", 0, 0, 0);
    zox_tst_check(devices_get_pressed_this_frame(zox_getv(pick, ZeviceButton)) && zox_getv(pick, ZeviceStick).x == 3,
        "3 gave [%.1f]", zox_getv(pick, ZeviceStick).x);
    keyboard_set_key(world, three, 0);
    // a map over it
    const entity over = zox_id(TstMapOver);
    zox_setv(over, InputMapPriority, 1);
    bind_key_axis(world, over, zox_id(TstActionPick), zox_key_space, (float2) { 7, 0 });
    keyboard_set_key(world, space, 1);
    zox_tst_input_actions_button(world, player, "space, the map over it off", 1, 1, 0);
    set_input_map(world, player, over, 1);
    zox_tst_input_actions_button(world, player, "space, the map over it on", 0, 0, 0);
    zox_tst_check(devices_get_pressed_this_frame(zox_getv(pick, ZeviceButton)) && zox_getv(pick, ZeviceStick).x == 7,
        "space over it gave [%.1f]", zox_getv(pick, ZeviceStick).x);
    zox_tst_input_actions_axis(world, player, "W and the stick, not bound over it", (float2) { 0.5f, 1.25f });
    set_input_map(world, player, over, 0);
    zox_tst_input_actions_button(world, player, "space, the map over it off again", 1, 1, 0);
    take_input_device(world, zox_id(TstMapTakes), zox_id(Keyboard), 2);
    set_input_map(world, player, zox_id(TstMapTakes), 1);
    zox_tst_input_actions_button(world, player, "space, the keyboard taken", 0, 0, 0);
    zox_tst_input_actions_axis(world, player, "W and the stick, the keyboard taken", (float2) { 0.5f, 0.25f });
    zox_delete(player);
}

void zox_tsts_input_actions(ecs* world) {
    zoxd_tag(TstActionAxis);
    zoxd_tag(TstActionButton);
    zoxd_tag(TstActionPick);
    zoxd_tag(TstMap);
    zoxd_tag(TstMapOver);
    zoxd_tag(TstMapTakes);
    // a module's own actions and map, as one imports them
    add_input_action(world, zox_id(TstActionAxis), 0, 1);
    add_input_action(world, zox_id(TstActionButton), 1, 0);
    add_input_action(world, zox_id(TstActionPick), 1, 1);
    const entity map = zox_id(TstMap);
    bind_key_axis(world, map, zox_id(TstActionAxis), zox_key_w, (float2) { 0, 1 });
    bind_input(world, map, zox_id(TstActionAxis), zox_id(Gamepad), zox_id(ZeviceStick), zox_device_stick_left);
    bind_key(world, map, zox_id(TstActionButton), zox_key_space);
    bind_input(world, map, zox_id(TstActionButton), zox_id(Mouse), zox_id(ZevicePointer), 0);
    zox_add(bind_input(world, map, zox_id(TstActionButton), zox_id(Mouse), zox_id(ZeviceWheel), zox_wheel_up), InputBindingLocked);
    bind_key_axis(world, map, zox_id(TstActionPick), zox_key_3, (float2) { 3, 0 });
    zox_tst_add("input_actions", zox_tst_input_actions_ready, zox_tst_input_actions_check, 10);
}
