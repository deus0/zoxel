// tst: navigation_begin, enabling a navigator selects the open window's first NavigationElement without another input
//  - a window opened after selects its NavigationStart, not its first element (a menu back on the button it was left by)
//  - a generic two-button window on the standalone UI canvas, no game or dialogue flow
//  - run: bash bsh/tst.sh navigation_begin
static entity zox_tst_navigation_pad = 0;
static entity zox_tst_navigation_first = 0;
static entity zox_tst_navigation_second = 0;

static byte zox_tst_navigation_begin_ready(ecs* world) {
    static int stage, frames;
    zox_tst_progress(stage * 1000 + frames);
    if (stage == 0) {
        zox_tst_waiting = "the UI fixture canvas";
        const entity canvas = zox_tst_ui_fixture_canvas(world);
        if (!canvas) {
            return 0;
        }
        zox_tst_navigation_pad = zox_ins(world, prefab_device);
        zox_add(zox_tst_navigation_pad, Gamepad);
        zox_setv(zox_tst_navigation_pad, Target, 0);
        prefab_add_navigator(world, zox_tst_navigation_pad);
        zox_set_parent(world, zox_tst_navigation_pad, dbg_player);
        zox_remove(zox_tst_navigation_pad, Disabled);
        zox_setv(dbg_player, DeviceMode, zox_device_mode_gamepad);
        const entity3 window = spawn_window_grid(world, prefab_window, canvas, "Navigation", int2_zero,
            (int2) { 160, 80 }, float2_half, 8, byte2_single(4), NULL);
        zox_tst_navigation_first = spawn_button(world, prefab_button, window.z, "First", int2_zero, int2_single(32),
            float2_half, zox_alignment_centre, 8, byte2_single(4), style_fill(world, zox_id(Button)), style_outline(world, zox_id(Button)), style_font(world, zox_id(Button)),
            style_font_outline(world, zox_id(Button))).x;
        spawn_button(world, prefab_button, window.z, "Second", int2_zero, int2_single(32), float2_half,
            zox_alignment_centre, 8, byte2_single(4), style_fill(world, zox_id(Button)), style_outline(world, zox_id(Button)), style_font(world, zox_id(Button)), style_font_outline(world, zox_id(Button)));
        zox_add(zox_tst_navigation_pad, Navigator);
        stage = 1;
        return 0;
    }
    frames++;
    if (stage == 1) {
        zox_tst_waiting = "the first window's button selected";
        if (zox_getv(zox_tst_navigation_pad, Target) == zox_tst_navigation_first) {
            const entity canvas = zox_get_parent_by_id(world, zox_tst_navigation_first, zox_id(Canvas));
            const entity3 window = spawn_window_grid(world, prefab_window, canvas, "Second window", int2_zero,
                (int2) { 160, 80 }, float2_half, 8, byte2_single(4), NULL);
            for (byte k = 0; k < 2; k++) {
                zox_tst_navigation_second = spawn_button(world, prefab_button, window.z, k ? "New selection" : "Above it",
                    int2_zero, int2_single(32), float2_half, zox_alignment_centre, 8, byte2_single(4),
                    style_fill(world, zox_id(Button)), style_outline(world, zox_id(Button)),
                    style_font(world, zox_id(Button)), style_font_outline(world, zox_id(Button))).x;
            }
            zox_add(zox_tst_navigation_second, NavigationStart);
            stage = 2;
        }
        return 0;
    }
    zox_tst_waiting = "the newly opened window selected over the old valid target";
    return zox_getv(zox_tst_navigation_pad, Target) == zox_tst_navigation_second;
}

static void zox_tst_navigation_begin_check(ecs* world) {
    zox_tst_ui_fixture_check(world);
    zox_tst_check(zox_valid(zox_tst_navigation_pad) && zox_has(zox_tst_navigation_pad, Navigator),
        "the open window's navigator is disabled");
    zox_tst_check(zox_valid(zox_tst_navigation_first) && zox_has(zox_tst_navigation_first, NavigationElement),
        "the first button isn't a NavigationElement");
    zox_tst_check(zox_valid(zox_tst_navigation_first) && zox_getv(zox_tst_navigation_pad, Target) == zox_tst_navigation_second,
        "the newly opened window wasn't selected over the old window's valid target");
}

// tst: navigation_slider, a slider is selectable and shows the shared selected colours
static void zox_tst_navigation_slider_check(ecs* world) {
    const entity slider = zox_ins(world, prefab_slider);
    const entity pad = zox_new();
    zox_setv(pad, Target, 0);
    zox_tst_check(zox_has(slider, Selectable) && zox_has(slider, SelectState) && zox_has(slider, SelectedFillColor) &&
        zox_has(slider, SelectedOutlineColor), "the slider lacks selection components");
    raycaster_select_element(world, pad, slider);
    zox_tst_check(zox_has(slider, SelectState) && zox_getv(slider, SelectState) == zox_state_select_trigger,
        "selecting the slider did not trigger its selection state");
    zox_setv(slider, SelectState, zox_state_select_active);
    zox_run(world, zox_id(element_selected_fill_color_system));
    zox_run(world, zox_id(element_selected_outline_color_system));
    zox_tst_check(color_equals(zox_getv(slider, FillColor), zox_getv(slider, SelectedFillColor)),
        "the selected slider's fill didn't change");
    zox_tst_check(color_equals(zox_getv(slider, OutlineColor), zox_getv(slider, SelectedOutlineColor)),
        "the selected slider's outline didn't change");
    zox_delete(slider);
    zox_delete(pad);
}

// tst: navigation_cancel, a selected window's navigation close button responds to a gamepad's B release
//  - while a field's edited, B ends its editing instead
static void zox_tst_navigation_cancel_check(ecs* world) {
    const entity canvas = zox_new();
    zox_add(canvas, Canvas);
    const entity window = zox_new();
    zox_add(window, Window);
    zox_set_parent(world, window, canvas);
    const entity header = zox_new();
    zox_add(header, Header);
    zox_set_parent(world, header, window);
    const entity close = zox_ins(world, prefab_button);
    zox_add(close, CloseButton);
    zox_setv(close, ClickEvent, button_event_close_window);
    zox_set_parent(world, close, header);
    zox_tst_check(zox_has(close, NavigationElement), "the window's close button isn't navigable");
    const entity player = zox_new();
    const entity pad = zox_new();
    zox_add(pad, DeviceNavigator);
    zox_setv(pad, Target, close);
    zox_set_parent(world, pad, player);
    const entity button = zox_new();
    zox_add(button, Zevice);
    zox_add(button, ZeviceButton);
    zox_setv(button, DeviceButtonType, zox_btn_b);
    zox_set_parent(world, button, pad);
    byte released = 0;
    devices_set_released_this_frame(&released, 1);
    zox_setv(button, ZeviceButton, released);
    input_field_focus = close;     // a field being edited: B ends its editing, the window stays
    zox_run(world, zox_id(cancel_menu_system));
    zox_tst_check(zox_valid(window) && !input_field_focus, "B while editing a field didn't only end its editing");
    zox_run(world, zox_id(cancel_menu_system));
    zox_tst_check(!zox_valid(window), "B didn't close the selected button's window");
    zox_delete(player);
    zox_delete(canvas);
}

static void zox_tsts_navigation() {
    zox_tst_add("navigation_cancel", zox_tst_navigation_spatial_ready, zox_tst_navigation_cancel_check, 10);
    zox_tst_add("navigation_slider", zox_tst_navigation_spatial_ready, zox_tst_navigation_slider_check, 10);
    zox_tst_add("navigation_repeat", zox_tst_navigation_spatial_ready, zox_tst_navigation_repeat_check, 10);
    zox_tst_add("navigation_scroll", zox_tst_navigation_spatial_ready, zox_tst_navigation_scroll_check, 10);
    zox_tst_add("navigation_begin", zox_tst_navigation_begin_ready, zox_tst_navigation_begin_check, 20);
    zox_tst_set_setup("navigation_begin", NULL, 1);
    zox_tst_add("window_close_navigable", zox_tst_window_close_navigable_ready, zox_tst_ui_fixture_check, 10);
    zox_tst_set_setup("window_close_navigable", NULL, 1);
    zox_tst_ui_set_app("window_close_navigable");
    zox_tst_add("navigation_spatial", zox_tst_navigation_spatial_ready, zox_tst_navigation_spatial_check, 20);
    zox_tst_add("navigation_pan_view", zox_tst_navigation_spatial_ready, zox_tst_navigation_pan_view_check, 10);
    zox_tst_add("slider_dpad", zox_tst_slider_dpad_ready, zox_tst_slider_dpad_check, 10);
    zox_tst_set_setup("navigation_pan_view", NULL, 1);
    zox_tst_set_setup("navigation_spatial", NULL, 1);
}
