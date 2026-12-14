// tst: navigation_spatial, navigation follows layout-space neighbours, not child order, inside and across windows
//  - either stick and the dpad's four directions work; exact layout positions and direct system runs, no frame timing
//  - run: bash bsh/tst.sh navigation_spatial
typedef struct {
    entity player;
    entity pad;
    entity sticks[2];
    entity dpad[4];
} zox_tst_nspatial_input;

static entity zox_tst_nspatial_element(ecs* world, entity window, float2 position) {
    const entity e = zox_new();
    zox_add(e, NavigationElement);
    zox_setv(e, LayoutPosition, ((int2) { position.x * 460, position.y * 460 }));
    zox_setv(e, LayoutSize, int2_single(24));
    zox_setv(e, Invisible, 0);
    zox_set_parent_non_fragment(world, e, window);
    return e;
}

static entity zox_tst_nspatial_window(ecs* world, entity canvas) {
    const entity e = zox_new();
    zox_add(e, Window);
    zox_set_parent_non_fragment(world, e, canvas);
    return e;
}

static void zox_tst_nspatial_reset(ecs* world, const zox_tst_nspatial_input* input) {
    for (byte i = 0; i < 2; i++) {
        zox_setv(input->sticks[i], ZeviceStick, float2_zero);
    }
    for (byte i = 0; i < 4; i++) {
        zox_setv(input->dpad[i], ZeviceButton, 0);
    }
    zox_setv(input->pad, NavigatorState, 0);
    zox_setv(input->pad, NavigatorTimer, 0);
}

static void zox_tst_nspatial_step(ecs* world, const zox_tst_nspatial_input* input, byte stick, float2 direction) {
    zox_tst_nspatial_reset(world, input);
    zox_setv(input->sticks[stick], ZeviceStick, direction);
    zox_run(world, zox_id(element_navigation_system));
}

static void zox_tst_nspatial_dpad(ecs* world, const zox_tst_nspatial_input* input, byte direction) {
    zox_tst_nspatial_reset(world, input);
    byte pressed = 0;
    devices_set_is_pressed(&pressed, 1);
    zox_setv(input->dpad[direction - zox_btn_dpad_up], ZeviceButton, pressed);
    zox_run(world, zox_id(element_navigation_system));
}

static byte zox_tst_navigation_spatial_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_navigation_spatial_check(ecs* world) {
    const entity camera = zox_new();
    zox_setv(camera, ScreenPosition, int2_zero);
    zox_setv(camera, PixelSize, int2_single(460));
    const entity canvas = zox_new();
    zox_add(canvas, Canvas);
    zox_setv(canvas, LayoutSize, int2_single(460));
    zox_set_link(world, canvas, CameraLink, camera);
    const entity first_window = zox_tst_nspatial_window(world, canvas);
    const entity second_window = zox_tst_nspatial_window(world, canvas);
    const entity left = zox_tst_nspatial_element(world, first_window, (float2) { -0.3f, 0 });
    const entity middle = zox_tst_nspatial_element(world, first_window, (float2) { -0.1f, 0 });
    const entity top = zox_tst_nspatial_element(world, first_window, (float2) { 0, 0.3f });
    const entity wrong = zox_tst_nspatial_element(world, first_window, (float2) { -0.4f, -0.3f });
    const entity close = zox_tst_nspatial_element(world, first_window, (float2) { 0, -0.1f });
    const entity other = zox_tst_nspatial_element(world, second_window, (float2) { 0.4f, -0.1f });
    const entity player = zox_new();
    zox_setv(player, DeviceMode, zox_device_mode_gamepad);
    const entity pad = zox_new();
    zox_add(pad, DeviceNavigator);
    zox_set_parent(world, pad, player);
    prefab_add_navigator(world, pad);
    zox_tst_nspatial_input input = { .player = player, .pad = pad };
    for (byte i = 0; i < 2; i++) {
        input.sticks[i] = zox_new();
        zox_add(input.sticks[i], ZeviceStick);
        zox_set_parent(world, input.sticks[i], pad);
    }
    for (byte i = 0; i < 4; i++) {
        input.dpad[i] = zox_new();
        zox_add(input.dpad[i], ZeviceButton);
        zox_setv(input.dpad[i], RealButtonIndex, zox_btn_dpad_up + i);
        zox_set_parent(world, input.dpad[i], pad);
    }
    zox_setv(pad, Target, left);
    zox_tst_nspatial_step(world, &input, 0, (float2) { -1, 0 });
    zox_tst_check(zox_getv(pad, Target) == middle, "outside a grid, right didn't pick the element immediately right");
    zox_setv(pad, Target, top);
    zox_tst_nspatial_step(world, &input, 0, (float2) { 0, -1 });
    zox_tst_check(zox_getv(pad, Target) == close, "down picked child order's far diagonal instead of the element directly below");
    zox_setv(pad, Target, close);
    zox_tst_nspatial_step(world, &input, 0, (float2) { -1, 0 });
    zox_tst_check(zox_getv(pad, Target) == other, "right at a window's edge didn't reach the next window's element");
    zox_setv(pad, Target, left);
    zox_tst_nspatial_step(world, &input, 1, (float2) { -1, 0 });
    zox_tst_check(zox_getv(pad, Target) == middle, "the second stick didn't navigate right");
    zox_setv(pad, Target, left);
    zox_tst_nspatial_dpad(world, &input, zox_btn_dpad_right);
    zox_tst_check(zox_getv(pad, Target) == middle, "dpad right selected [%lu], expected [%lu]", zox_getv(pad, Target), middle);
    zox_tst_nspatial_dpad(world, &input, zox_btn_dpad_left);
    zox_tst_check(zox_getv(pad, Target) == left, "dpad left didn't navigate back left");
    zox_setv(pad, Target, top);
    zox_tst_nspatial_dpad(world, &input, zox_btn_dpad_down);
    zox_tst_check(zox_getv(pad, Target) == close, "dpad down selected [%lu], expected [%lu]", zox_getv(pad, Target), close);
    zox_tst_nspatial_dpad(world, &input, zox_btn_dpad_up);
    zox_tst_check(zox_getv(pad, Target) == middle, "dpad up didn't choose the nearer element above");
    zox_tst_nspatial_dpad(world, &input, zox_btn_dpad_up);
    zox_tst_check(zox_getv(pad, Target) == top, "dpad up didn't continue to the top element");
    zox_setv(pad, Target, left);
    zox_tst_nspatial_reset(world, &input);
    zox_run(world, zox_id(element_navigation_system));
    zox_tst_check(zox_getv(pad, Target) == left, "released sticks and dpad still moved the selection");
    zox_delete(player);
    zox_delete(canvas);
    zox_delete(camera);
}

// a held stick's frame of dt seconds, the navigation system run as the game runs it
static void zox_tst_nrepeat_frame(ecs* world, entity stick, float y, double dt) {
    const double previous = zox_delta_time;
    zox_delta_time = dt;
    zox_setv(stick, ZeviceStick, ((float2) { 0, y }));
    zox_run(world, zox_id(element_navigation_system));
    zox_delta_time = previous;
}

// tst: navigation_repeat, a push steps once (a Quest's stick skipped every other button)
//  - held, the first repeat waits ui_navigation_delay; a stick wobbling round the push's cutoff doesn't step again
//  - let go and pushed again, it steps at once
static void zox_tst_navigation_repeat_check(ecs* world) {
    const entity canvas = zox_new();
    zox_add(canvas, Canvas);
    zox_setv(canvas, LayoutSize, int2_single(460));
    const entity window = zox_tst_nspatial_window(world, canvas);
    entity rows[4];
    for (byte i = 0; i < 4; i++) {
        rows[i] = zox_tst_nspatial_element(world, window, (float2) { 0, -0.1f * i });
    }
    const entity player = zox_new();
    zox_setv(player, DeviceMode, zox_device_mode_gamepad);
    const entity pad = zox_new();
    zox_add(pad, DeviceNavigator);
    zox_set_parent(world, pad, player);
    prefab_add_navigator(world, pad);
    const entity stick = zox_new();
    zox_add(stick, ZeviceStick);
    zox_set_parent(world, stick, pad);
    zox_setv(pad, Target, rows[0]);
    zox_tst_nrepeat_frame(world, stick, 0, 0.02);
    zox_tst_nrepeat_frame(world, stick, -1, 0.02);
    zox_tst_check(zox_getv(pad, Target) == rows[1], "a push down didn't step to the row below");
    for (int i = 0; i < 20; i++) {      // 0.4s held, wobbling round the cutoff
        zox_tst_nrepeat_frame(world, stick, i % 2 ? -0.5f : -0.8f, 0.02);
    }
    zox_tst_check(zox_getv(pad, Target) == rows[1], "a push held under the first repeat's delay stepped again");
    for (int i = 0; i < 6; i++) {
        zox_tst_nrepeat_frame(world, stick, -1, 0.02);
    }
    zox_tst_check(zox_getv(pad, Target) == rows[2], "held past the delay, it didn't repeat");
    zox_tst_nrepeat_frame(world, stick, 0, 0.02);
    zox_tst_nrepeat_frame(world, stick, -1, 0.02);
    zox_tst_check(zox_getv(pad, Target) == rows[3], "let go and pushed again, it didn't step at once");
    zox_delete(player);
    zox_delete(canvas);
}

// tst: navigation_scroll, stepping below a list's shown rows selects the next row and scrolls it into view
static void zox_tst_navigation_scroll_check(ecs* world) {
    const entity canvas = zox_new();
    zox_add(canvas, Canvas);
    const entity window = zox_tst_nspatial_window(world, canvas);
    const entity list = zox_new();
    zox_setv(list, ListStart, 0);
    zox_setv(list, ListVisible, 2);
    zox_set_parent_non_fragment(world, list, window);
    entity rows[3];
    for (byte i = 0; i < 3; i++) {
        rows[i] = zox_tst_nspatial_element(world, list, (float2) { 0, -0.05f * i });
        zox_setv(rows[i], ChildIndex, i);
        zox_setv(rows[i], Invisible, i == 2);
    }
    const entity player = zox_new();
    zox_setv(player, DeviceMode, zox_device_mode_gamepad);
    const entity pad = zox_new();
    zox_add(pad, DeviceNavigator);
    zox_set_parent(world, pad, player);
    prefab_add_navigator(world, pad);
    const entity stick = zox_new();
    zox_add(stick, ZeviceStick);
    zox_set_parent(world, stick, pad);
    zox_setv(pad, Target, rows[0]);
    for (byte i = 0; i < 2; i++) {
        zox_setv(stick, ZeviceStick, ((float2) { 0, -1 }));
        zox_setv(pad, NavigatorState, 0);
        zox_setv(pad, NavigatorTimer, 0);
        zox_run(world, zox_id(element_navigation_system));
    }
    zox_tst_check(zox_getv(pad, Target) == rows[2], "the row below the shown rows wasn't selected");
    zox_tst_check(zox_getv(list, ListStart) == 1, "the list didn't scroll below its first two rows");
    zox_delete(window);
    const entity parts = zox_tst_nspatial_window(world, canvas);
    const entity diagram = zox_new();
    zox_add(diagram, ListFreeform);
    zox_setv(diagram, LayoutSize, int2_single(100));
    zox_set_parent_non_fragment(world, diagram, parts);
    entity icons[2];
    for (int i = 0; i < 2; i++) {
        const entity frame = zox_new();
        zox_setv(frame, LayoutSize, int2_single(24));
        zox_setv(frame, LayoutPosition, ((int2) { i * 64, -i * 80 }));
        zox_set_parent_non_fragment(world, frame, diagram);
        icons[i] = zox_tst_nspatial_element(world, frame, float2_zero);
    }
    zox_setv(pad, Target, icons[0]);
    zox_setv(stick, ZeviceStick, ((float2) { 0, -1 }));
    zox_setv(pad, NavigatorState, 0);
    zox_setv(pad, NavigatorTimer, 0);
    zox_run(world, zox_id(element_navigation_system));
    const int x = zox_has(diagram, ListScrollX) ? zox_getv(diagram, ListScrollX) : 0;
    const int y = zox_has(diagram, ListScrollY) ? zox_getv(diagram, ListScrollY) : 0;
    zox_tst_check(zox_getv(pad, Target) == icons[1], "the nested icon below the diagram viewport wasn't selected");
    zox_tst_check(abs(64 - x) + 12 <= 50 && abs(-80 + y) + 12 <= 50,
        "the selected diagram frame is still outside the viewport");

    zox_delete(player);
    zox_delete(canvas);
}

// tst: navigation_pan_view, a gamepad on a pan view (navigation_pan_view_system, run as the game runs it)
//  - a navigator in gamepad mode, its selection a panel in a pan view, a left and a right stick and an RT button
//  - the left stick held right: the view stays (it moves the selection); the right stick held right: it scrolls right
//  - RT pressed: it zooms in a step; a selection outside a pan view: nothing moves
static void zox_tst_navigation_pan_view_check(ecs* world) {
    const entity list = zox_new();
    zox_setv(list, LayoutSize, int2_single(200));
    make_list_pannable(world, list);
    const entity panel = zox_new();
    zox_setv(panel, LayoutPosition, int2_zero);
    zox_setv(panel, LayoutSize, ((int2) { 40, 20 }));
    zox_set_parent_non_fragment(world, panel, list);
    const entity player = zox_new();
    zox_setv(player, DeviceMode, zox_device_mode_gamepad);
    const entity pad = zox_new();
    zox_add(pad, DeviceNavigator);
    zox_add(pad, Device);
    zox_set_parent(world, pad, player);
    prefab_add_navigator(world, pad);
    entity sticks[2];
    for (byte i = 0; i < 2; i++) {
        sticks[i] = zox_new();
        zox_setv(sticks[i], ZeviceStick, float2_zero);
        zox_setv(sticks[i], DeviceButtonType, i ? zox_device_stick_right : zox_device_stick_left);
        zox_set_parent(world, sticks[i], pad);
    }
    const entity rt = zox_new();
    zox_setv(rt, ZeviceButton, 0);
    zox_setv(rt, DeviceButtonType, zox_btn_rt);
    zox_set_parent(world, rt, pad);
    zox_setv(pad, Target, panel);
    zox_setv(sticks[0], ZeviceStick, ((float2) { 1, 0 }));
    zox_run(world, zox_id(navigation_pan_view_system));
    zox_tst_check(zox_getv(list, ListScrollX) == 0, "the left stick scrolled the view [%i]", zox_getv(list, ListScrollX));
    zox_setv(sticks[0], ZeviceStick, float2_zero);
    zox_setv(sticks[1], ZeviceStick, ((float2) { 1, 0 }));
    zox_run(world, zox_id(navigation_pan_view_system));
    const int scrolled = zox_getv(list, ListScrollX);
    zox_tst_check(scrolled > 0, "the right stick held right scrolled the view [%i], not right", scrolled);
    zox_setv(sticks[1], ZeviceStick, float2_zero);
    byte pressed = 0;
    devices_set_pressed_this_frame(&pressed, 1);
    zox_setv(rt, ZeviceButton, pressed);
    zox_run(world, zox_id(navigation_pan_view_system));
    zox_tst_check(zox_getv(list, ListZoom) == 1.5f, "RT zoomed to [%.2f], not a step in (1.5)", zox_getv(list, ListZoom));
    zox_setv(rt, ZeviceButton, 0);
    const int zoomed = zox_getv(list, ListScrollX);     // zooming scales the scroll with it
    const entity outside = zox_new();
    zox_setv(pad, Target, outside);
    zox_setv(sticks[1], ZeviceStick, ((float2) { 1, 0 }));
    zox_run(world, zox_id(navigation_pan_view_system));
    zox_tst_check(zox_getv(list, ListScrollX) == zoomed, "a selection outside the view scrolled it");
    zox_delete(player);
    zox_delete(list);
    zox_delete(outside);
}
