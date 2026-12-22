// the actionbar's and the camera's actions, and what presses them
void spawn_actions_controllers3(ecs* world) {
    const entity buttons[] = {
        zox_id(ActionStepNext), zox_id(ActionStepBack), zox_id(ActionCameraMode), zox_id(ActionFreeCamera),
    };
    for (uint i = 0; i < sizeof(buttons) / sizeof(*buttons); i++) {
        add_input_action(world, buttons[i], 1, 0);
    }
    add_input_action(world, zox_id(ActionPick), 1, 1);
    const entity map = zox_id(MapGameplay);
    // the wheel only steps while the mouse is locked, unlocked it scrolls ui
    zox_add(bind_input(world, map, zox_id(ActionStepNext), zox_id(Mouse), zox_id(ZeviceWheel), zox_wheel_up), InputBindingLocked);
    zox_add(bind_input(world, map, zox_id(ActionStepBack), zox_id(Mouse), zox_id(ZeviceWheel), zox_wheel_down), InputBindingLocked);
    bind_button(world, map, zox_id(ActionStepNext), zox_btn_rb);
    bind_button(world, map, zox_id(ActionStepBack), zox_btn_lb);
    bind_button(world, map, zox_id(ActionStepNext), zox_btn_dpad_right);
    bind_button(world, map, zox_id(ActionStepBack), zox_btn_dpad_left);
    for (byte i = 0; i < 10; i++) {
        bind_key_axis(world, map, zox_id(ActionPick), i == 9 ? zox_key_0 : zox_key_1 + i, (float2) { i, 0 });
    }
    bind_key(world, map, zox_id(ActionCameraMode), zox_key_F2);
    bind_button(world, map, zox_id(ActionCameraMode), zox_btn_right_stick_push);
    bind_key(world, zox_id(MapGlobal), zox_id(ActionFreeCamera), zox_key_F1);     // in any state
}
