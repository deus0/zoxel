// tst: window_close_navigable, a window with nothing to select (the identity window's mug shot and lines, the mirror's
//  render) has its close button selectable: a navigator begins on it (raycaster_select_first_button), not on nothing
//  - a window with only a frame in its body, its close button made navigable, a navigator's first selection

static byte zox_tst_window_close_navigable_ready(ecs* world) {
    zox_tst_waiting = "the fixture canvas";
    const entity canvas = zox_tst_ui_fixture_canvas(world);
    if (!canvas) {
        return 0;
    }
    const entity3 window = spawn_window(world, prefab_window, prefab_body, "Who", canvas, int2_zero, (int2) { 120, 80 },
        float2_half, 12, byte2_single(4), button_event_close_window);
    spawn_uic(world, prefab_element_frame, window.z, float2_half, int2_zero, int2_single(40), int2_single(40),
        (color) { 0, 0, 0, 255 }, (color) { 0, 0, 0, 255 });
    window_close_navigable(world, window.x);
    const entity close = zox_get_child_by_id_recursive(world, window.x, zox_id(CloseButton));
    const entity navigator = zox_new();
    zox_setv(navigator, Target, 0);
    raycaster_select_first_button(world, navigator, window.x);
    zox_tst_check(zox_valid(close), "the window has no close button");
    zox_tst_check(zox_getv(navigator, Target) == close, "the navigator began on [%lu], not its close button",
        zox_getv(navigator, Target));
    zox_delete(navigator);
    return 1;
}
