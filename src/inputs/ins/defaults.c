// the engine's own actions and what presses them; a module or a game adds its own the same way
void spawn_input_defaults(ecs* world) {
    const entity axes[] = { zox_id(ActionMove), zox_id(ActionLook) };
    const entity buttons[] = {
        zox_id(ActionRun), zox_id(ActionCrouch), zox_id(ActionCrouchToggle), zox_id(ActionJump), zox_id(ActionRise),
        zox_id(ActionSink), zox_id(ActionPrimary), zox_id(ActionUse), zox_id(ActionPause), zox_id(ActionMenus),
    };
    for (uint i = 0; i < sizeof(axes) / sizeof(*axes); i++) {
        add_input_action(world, axes[i], 0, 1);
    }
    for (uint i = 0; i < sizeof(buttons) / sizeof(*buttons); i++) {
        add_input_action(world, buttons[i], 1, 0);
    }
    const entity map = zox_id(MapGameplay);
    bind_key_axis(world, map, zox_id(ActionMove), zox_key_w, (float2) { 0, 1 });
    bind_key_axis(world, map, zox_id(ActionMove), zox_key_s, (float2) { 0, -1 });
    bind_key_axis(world, map, zox_id(ActionMove), zox_key_a, (float2) { 1, 0 });
    bind_key_axis(world, map, zox_id(ActionMove), zox_key_d, (float2) { -1, 0 });
    bind_input(world, map, zox_id(ActionMove), zox_id(Gamepad), zox_id(ZeviceStick), zox_device_stick_left);
    bind_input(world, map, zox_id(ActionMove), zox_id(Touchscreen), zox_id(ZeviceStick), zox_device_stick_left);
    bind_input(world, map, zox_id(ActionLook), zox_id(Gamepad), zox_id(ZeviceStick), zox_device_stick_right);
    bind_input(world, map, zox_id(ActionLook), zox_id(Touchscreen), zox_id(ZeviceStick), zox_device_stick_right);
    bind_key(world, map, zox_id(ActionRun), zox_key_left_shift);
    bind_button(world, map, zox_id(ActionRun), zox_btn_x);
    bind_key(world, map, zox_id(ActionCrouch), zox_key_left_control);
    bind_button(world, map, zox_id(ActionCrouchToggle), zox_btn_left_stick_push);
    bind_key(world, map, zox_id(ActionJump), zox_key_space);
    bind_button(world, map, zox_id(ActionJump), zox_btn_a);
    bind_key(world, map, zox_id(ActionRise), zox_key_e);
    bind_key(world, map, zox_id(ActionSink), zox_key_q);
    bind_input(world, map, zox_id(ActionPrimary), zox_id(Mouse), zox_id(ZevicePointer), 0);
    bind_button(world, map, zox_id(ActionPrimary), zox_btn_rt);
    bind_input(world, map, zox_id(ActionUse), zox_id(Mouse), zox_id(ZevicePointerRight), 0);
    bind_button(world, map, zox_id(ActionUse), zox_btn_lt);
    // the same keys in and out of the menus
    const entity maps[] = { map, zox_id(MapMenus) };
    for (uint i = 0; i < 2; i++) {
        zox_setv(maps[i], InputMapPriority, 10);
        bind_key(world, maps[i], zox_id(ActionPause), zox_key_escape);
        bind_key(world, maps[i], zox_id(ActionPause), zox_key_enter);
        bind_button(world, maps[i], zox_id(ActionPause), zox_btn_start);
        bind_key(world, maps[i], zox_id(ActionMenus), zox_key_r);
        bind_button(world, maps[i], zox_id(ActionMenus), zox_btn_y);
    }
    // talking, escape leaves the dialogue: enter and start may press its choices
    zox_setv(zox_id(MapDialogue), InputMapPriority, 10);
    bind_key(world, zox_id(MapDialogue), zox_id(ActionPause), zox_key_escape);
}
