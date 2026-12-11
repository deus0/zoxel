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
