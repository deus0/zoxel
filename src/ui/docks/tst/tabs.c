// tst: window_tabs, tabs over the view (docks/fun/tabs.c): two opened, clicked between, closed by their x
//  - one shows at a time, under the strip; the camera's view is what's left; none open: no strip, all of the view
//  - run: bash bsh/tst.sh window_tabs
static entity zox_tst_tabs_spawn(ecs* world, entity canvas, const char* title, entity target) {
    const entity content = spawn_styled_panel(world, canvas, int2_zero, int2_single(8), zox_id(WorkspaceSurface), 0);
    zox_setv(content, Target, target);
    dock_tab_open(world, canvas, content, title);
    return content;
}

static byte zox_tst_tabs_shown(ecs* world, entity canvas, entity shown, entity hidden) {
    return !zox_has(shown, Invisible) && zox_has(hidden, Invisible) &&
        zox_get_link(world, dock_tabs_strip(world, canvas), ActiveLink) == dock_tab_button(world, canvas, shown);
}

static void zox_tst_tabs_view(ecs* world, entity canvas, entity camera, int height) {
    const int2 size = zox_getv(canvas, LayoutSize);
    const float4 cell = zox_getv(camera, ScreenToCanvas);
    zox_tst_check(int2_equals(screen_to_canvas_size(size, cell), ((int2) { size.x, height })),
        "the view isn't [%i] high", height);
}

static byte zox_tst_tabs_ready(ecs* world) {
    static int step;
    static entity canvas, first, second;
    zox_tst_progress(step);
    if (!canvas) {
        canvas = zox_tst_ui_fixture_canvas(world);
    }
    const entity camera = zox_valid(dbg_player) ? zox_get_link(world, dbg_player, CameraLink) : 0;
    if (!canvas || !zox_valid(camera) || zox_has(canvas, Dirty)) {
        return 0;
    }
    const int2 size = zox_getv(canvas, LayoutSize);
    switch (step++) {
        case 0:
            first = zox_tst_tabs_spawn(world, canvas, "First", canvas);
            second = zox_tst_tabs_spawn(world, canvas, "Second", camera);
            break;
        case 1:
            zox_tst_check(int2_equals(zox_getv(second, LayoutSize), ((int2) { size.x, size.y - dock_tabs_height })),
                "a tab doesn't fill the view under the strip");
            zox_tst_tabs_view(world, canvas, camera, size.y - dock_tabs_height);
            zox_tst_check(zox_tst_tabs_shown(world, canvas, second, first), "the tab opened last isn't the one shown");
            zox_tst_check(dock_tab_find(world, canvas, canvas) == first && !dock_tab_find(world, canvas, dbg_player),
                "a tab isn't found by what it shows");
            zox_tst_click(world, dbg_player, dock_tab_button(world, canvas, first));
            break;
        case 2:
            zox_tst_check(zox_tst_tabs_shown(world, canvas, first, second), "a clicked tab isn't the one shown");
            zox_tst_click(world, dbg_player, dock_tab_button(world, canvas, 0));
            break;
        case 3:
            zox_tst_check(zox_has(first, Invisible) && zox_has(second, Invisible), "a tab shows over the scene's");
            dock_tab_select(world, canvas, first);
            break;
        case 4:
            zox_tst_click(world, dbg_player,
                zox_get_child_by_id(world, dock_tab_button(world, canvas, first), zox_id(Button)));
            break;
        case 5:
            zox_tst_waiting = "the closed tab to go";
            if (zox_valid(first)) {
                step--;
                return 0;
            }
            break;
        case 6:
            zox_tst_check(!zox_has(second, Invisible), "nothing shown in place of a closed tab");
            zox_delete(second);
            break;
        case 7:
            zox_tst_waiting = "the strip to go";
            step -= zox_valid(dock_tabs_strip(world, canvas));
            break;
        default:
            zox_tst_tabs_view(world, canvas, camera, size.y);
            return 1;
    }
    return 0;
}
