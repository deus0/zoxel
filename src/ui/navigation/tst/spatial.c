// tst: navigation_spatial, navigation follows layout-space neighbours, not child order, inside and across windows
//  - exact layout positions and direct system runs, no frame timing
//  - run: bash bsh/tst.sh navigation_spatial
typedef struct {
    entity player;
    entity pad;
    entity stick;
} zox_tst_nspatial_input;

static entity zox_tst_nspatial_element(ecs* world, entity window, float2 position) {
    const entity e = zox_new();
    zox_add(e, NavigationElement);
    zox_setv(e, LayoutPosition, ((int2) { position.x * 460, position.y * 460 }));
    zox_setv(e, LayoutSize, int2_single(24));
    zox_setv(e, RenderDisabled, 0);
    zox_set_parent_non_fragment(world, e, window);
    return e;
}

static entity zox_tst_nspatial_window(ecs* world, entity canvas) {
    const entity e = zox_new();
    zox_add(e, Window);
    zox_set_parent_non_fragment(world, e, canvas);
    return e;
}

static void zox_tst_nspatial_step(ecs* world, const zox_tst_nspatial_input* input, float2 direction) {
    zox_setv(input->stick, ZeviceStick, direction);
    zox_setv(input->pad, NavigatorState, 0);
    zox_setv(input->pad, NavigatorTimer, 0);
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
    const entity near = zox_tst_nspatial_element(world, first_window, (float2) { 0, -0.1f });
    const entity other = zox_tst_nspatial_element(world, second_window, (float2) { 0.4f, -0.1f });
    const entity player = zox_new();
    zox_setv(player, DeviceMode, zox_device_mode_gamepad);
    const entity pad = zox_new();
    zox_add(pad, DeviceNavigator);
    zox_set_parent(world, pad, player);
    prefab_add_navigator(world, pad);
    const entity stick = zox_new();
    zox_add(stick, ZeviceStick);
    zox_set_parent(world, stick, pad);
    zox_tst_nspatial_input input = { player, pad, stick };
    zox_setv(pad, Target, left);
    zox_tst_nspatial_step(world, &input, (float2) { -1, 0 });
    zox_tst_check(zox_getv(pad, Target) == middle, "outside a grid, right didn't pick the element immediately right");
    zox_setv(pad, Target, top);
    zox_tst_nspatial_step(world, &input, (float2) { 0, -1 });
    zox_tst_check(zox_getv(pad, Target) == near, "down picked child order's far diagonal instead of the element directly below");
    zox_setv(pad, Target, near);
    zox_tst_nspatial_step(world, &input, (float2) { -1, 0 });
    zox_tst_check(zox_getv(pad, Target) == other, "right at a window's edge didn't reach the next window's element");
    zox_delete(player);
    zox_delete(canvas);
    zox_delete(camera);
}
