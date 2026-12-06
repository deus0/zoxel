// tst: navigation_begin, enabling a navigator selects the open window's first NavigationElement without another input
//  - a generic two-button window on the standalone UI canvas, no game or dialogue flow
//  - run: bash bsh/tst.sh navigation_begin
static entity zox_tst_navigation_pad = 0;
static entity zox_tst_navigation_first = 0;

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
        zox_add(zox_tst_navigation_pad, NavigatorDisabled);
        const entity3 window = spawn_window_grid(world, prefab_window, canvas, "Navigation", int2_zero,
            (int2) { 160, 80 }, float2_half, 8, byte2_single(4), NULL);
        zox_tst_navigation_first = spawn_button(world, prefab_button, window.z, "First", int2_zero, int2_single(32),
            float2_half, zox_alignment_centre, 8, byte2_single(4), button_fill, button_outline, button_font_fill,
            button_font_outline).x;
        spawn_button(world, prefab_button, window.z, "Second", int2_zero, int2_single(32), float2_half,
            zox_alignment_centre, 8, byte2_single(4), button_fill, button_outline, button_font_fill, button_font_outline);
        zox_remove(zox_tst_navigation_pad, NavigatorDisabled);
        stage = 1;
        return 0;
    }
    zox_tst_waiting = "the window's first button selected";
    frames++;
    return zox_getv(zox_tst_navigation_pad, Target) == zox_tst_navigation_first || frames > 120;
}

static void zox_tst_navigation_begin_check(ecs* world) {
    zox_tst_ui_fixture_check(world);
    zox_tst_check(zox_valid(zox_tst_navigation_pad) && !zox_has(zox_tst_navigation_pad, NavigatorDisabled),
        "the open window's navigator is disabled");
    zox_tst_check(zox_valid(zox_tst_navigation_first) && zox_has(zox_tst_navigation_first, NavigationElement),
        "the first button isn't a NavigationElement");
    zox_tst_check(zox_valid(zox_tst_navigation_pad) && zox_getv(zox_tst_navigation_pad, Target) == zox_tst_navigation_first,
        "the window's first button wasn't selected automatically");
}

static void zox_tsts_navigation() {
    zox_tst_add("navigation_begin", zox_tst_navigation_begin_ready, zox_tst_navigation_begin_check, 20);
    zox_tst_set_setup("navigation_begin", NULL, 1);
    zox_tst_add("navigation_spatial", zox_tst_navigation_spatial_ready, zox_tst_navigation_spatial_check, 20);
    zox_tst_set_setup("navigation_spatial", NULL, 1);
}
