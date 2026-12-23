// tst: slider_dpad, a gamepad's held dpad right steps a selected slider (navigation_slider_system)
//  - a navigator in gamepad mode, its target a slider's handle, a dpad right held: the handle moves right a step
//  - the dpad released: the handle stays where the step left it
//  - run: bash bsh/tst.sh slider_dpad
static byte zox_tst_slider_dpad_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_slider_dpad_check(ecs* world) {
    const entity player = zox_new();
    zox_setv(player, DeviceMode, zox_device_mode_gamepad);
    const entity pad = zox_new();
    zox_add(pad, DeviceNavigator);
    zox_add(pad, Device);
    zox_set_parent(world, pad, player);
    prefab_add_navigator(world, pad);
    const entity dpad = zox_new();
    zox_setv(dpad, DeviceButtonType, zox_btn_dpad_right);
    zox_set_parent(world, dpad, pad);
    const entity slider = zox_new();
    zox_add(slider, SliderLabel);
    const entity handle = zox_new();
    zox_setv(handle, SlideBounds, ((float2) { 0, 1 }));
    zox_setv(handle, LayoutConstraints, ((int4) { 0, 100, 0, 0 }));
    zox_setv(handle, LayoutPosition, ((int2) { 50, 0 }));
    zox_set_parent(world, handle, slider);
    zox_setv(pad, Target, handle);
    byte pressed = 0;
    devices_set_is_pressed(&pressed, 1);
    zox_setv(dpad, ZeviceButton, pressed);
    zox_run(world, zox_id(navigation_slider_system));
    const int stepped = zox_getv(handle, LayoutPosition).x;
    zox_tst_check(stepped > 50, "the held dpad right didn't step the handle right [%i]", stepped);
    zox_setv(dpad, ZeviceButton, 0);
    zox_run(world, zox_id(navigation_slider_system));
    const int stayed = zox_getv(handle, LayoutPosition).x;
    zox_tst_check(stayed == stepped, "the released dpad moved the handle to [%i], it stays at %i", stayed, stepped);
    zox_delete(player);
    zox_delete(slider);
}
