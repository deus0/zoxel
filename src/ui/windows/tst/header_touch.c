static byte zox_tst_header_touch_ready(ecs* world) {
    static entity canvas, window;
    static int step;
    zox_tst_progress(step);
    if (!canvas) {
        canvas = zox_tst_ui_fixture_canvas(world);
        if (!canvas) {
            return 0;
        }
    }
    const int2 screen = zox_getv(main_app, WindowSize);
    if (step < 2) {
        zox_tst_touch(screen, (int2) { 8, 8 }, step == 0);
        step++;
        return 0;
    }
    if (zox_getv(dbg_player, DeviceMode) != zox_device_mode_touchscreen) {
        return 0;
    }
    if (!window) {
        window = spawn_window_list_at(world, prefab_window, canvas, int2_zero, (int2) { 220, 160 },
            zox_alignment_left, float2_half, "Touch", 18, 12, byte2_single(2), 6, 1,
            (ClickEvent) { button_event_close_window }).x;
        return 0;
    }
    const entity header = zox_get_child_by_id(world, window, zox_id(Header));
    static int2 point;
    if (step == 2) {
        zox_tst_waiting = "the window header layout";
        if (!zox_tst_ui_pointer_position(world, canvas, header, &point) ||
            zox_getv(window, LocalScale1) != 1 || zox_getv(header, Position2).y == 0) {
            return 0;
        }
        zox_add_tooltip_text(world, header, "Window header");
        const entity tooltip = zox_get_child_by_id(world, canvas, zox_id(Tooltip));
        if (zox_valid(tooltip)) {
            zox_link(world, header, TooltipLink, tooltip);
        }
        // Land inside the header with the top resize strip also inside the fingertip.
        point.y += zox_getv(header, LayoutSize).y / 2 - 3;
        zox_tst_touch(screen, point, 1);
        step++;
        return 0;
    }
    if (step == 4) {
        if (zox_screenshot_request[0]) {
            return 0;
        }
        zox_tst_check(zox_tst_touch_target(world, dbg_player) == header, "finger on header selected another control");
        zox_tst_touch(screen, point, 0);
        step++;
        return 0;
    }
    if (step == 5) {
        const entity tooltip = zox_get_child_by_id(world, canvas, zox_id(Tooltip));
        zox_tst_waiting = "the header tooltip after the finger is lifted";
        if (zox_tst_touch_pointer(world, dbg_player) || !zox_valid(tooltip) ||
            zox_get_link(world, tooltip, TooltipLink) != header || !zox_get(tooltip, TextData)->length) {
            return 0;
        }
        zox_tst_ui_capture("header_tap_tooltip.ppm");
        step++;
        return 0;
    }
    if (step == 6) {
        if (zox_screenshot_request[0]) {
            return 0;
        }
        zox_tst_touch_end();
        return 1;
    }
    const entity hit = zox_tst_touch_target(world, dbg_player);
    const entity finger = zox_tst_touch_pointer(world, dbg_player);
    const int2 pos = finger ? zox_getv(finger, ZevicePointerPosition) : int2_zero;
    static char waiting[160];
    snprintf(waiting, sizeof(waiting), "finger at [%i,%i] to hit header at [%i,%i] (target [%s])",
        pos.x, pos.y, point.x, point.y, hit ? zox_getn(hit) : "none");
    zox_tst_waiting = waiting;
    if (!hit || abs(pos.x - point.x) > 1 || abs(pos.y - point.y) > 1) {
        return 0;
    }
    zox_log("[tst] header touch selected [%s] at [%i,%i]", zox_getn(hit), point.x, point.y);
    zox_tst_ui_capture("header_touch.ppm");
    step++;
    return 0;
}
