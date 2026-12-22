// tst: pan_view, a pannable freeform list (fun/pan.c): right drag pans it, the wheel zooms everything in it
//  - a panel (a fitted text in it) and a line in a pan view, by the fake mouse
//  - right dragged by [30 -10]: its scroll and the panel on screen move by it
//  - a wheel notch up over the panel's middle: zoom 1.5, the panel, its text's font and the line 1.5 times, the point
//      under the pointer (the panel's middle) stays put, within 2 pixels (bounds snap to whole pixels)
//  - before: zooming in a system read its zoom back before the set landed (deferred), nothing scaled
//  - many notches: the zoom stops at its last step (3)
//  - run: bash bsh/tst.sh pan_view
static entity zox_tst_pan_list, zox_tst_pan_panel, zox_tst_pan_text, zox_tst_pan_line, zox_tst_pan_grid;

static byte zox_tst_pan_view_ready(ecs* world) {
    static entity canvas;
    static int step, frames;
    static int2 panel_at, start;
    zox_tst_progress(step);
    frames++;
    switch (step) {
        case 0: {
            zox_tst_waiting = "the fixture canvas";
            canvas = zox_tst_ui_fixture_canvas(world);
            if (!canvas) {
                return 0;
            }
            const int2 size = { 320, 240 };
            zox_tst_pan_list = spawn_uic(world, prefab_list, canvas, float2_half, int2_zero, size, size,
                (color) { 20, 20, 30, 255 }, (color) { 60, 60, 80, 255 });
            make_list_pannable(world, zox_tst_pan_list);
            zox_add(zox_tst_pan_list, Mask);
            zox_tst_pan_grid = spawn_pan_grid(world, zox_tst_pan_list);
            zox_tst_pan_panel = spawn_uic(world, prefab_element, zox_tst_pan_list, float2_half, (int2) { 40, 20 },
                (int2) { 60, 30 }, (int2) { 60, 30 }, (color) { 90, 90, 120, 255 }, (color) { 200, 200, 220, 255 });
            zox_tst_pan_text = spawn_text(world, prefab_text, zox_tst_pan_panel, int2_zero, float2_half, 12,
                zox_alignment_centre, byte2_single(2), "node", color_white, color_black);
            zox_add(zox_tst_pan_text, TextFit);
            zox_setv(zox_tst_pan_text, TextFitFontSize, 12);
            zox_setv(zox_tst_pan_text, TextFitWidth, 60);
            zox_tst_pan_line = spawn_ui_line2(world, zox_tst_pan_list, int2_zero, (int2) { 40, 20 }, float2_half,
                float2_half, color_white, 2, 0, float2_zero, int2_zero, 0);
            break;
        }
        case 1:
            zox_tst_waiting = "the panel laid out";
            if (frames < 3 || !zox_tst_ui_pointer_position(world, canvas, zox_tst_pan_panel, &panel_at)) {
                return 0;
            }
            pan_view_apply(world, zox_tst_pan_list);     // at zoom 1: keeps their places, moves nothing
            start = panel_at;
            zox_tst_mouse_right(start, 1);
            break;
        case 2:
            zox_tst_waiting = "the pan view grabbed by the right button";
            if (zox_get_link(world, zox_tst_pan_list, PanDraggerLink) != zox_tst_mouse_pointer(world, dbg_player)) {
                return 0;
            }
            zox_tst_mouse_right(int2_add(start, (int2) { 30, -10 }), 1);
            break;
        case 3:
            zox_tst_waiting = "the drag to move it";
            if (zox_getv(zox_tst_pan_list, ListScrollX) != -30) {
                return 0;
            }
            zox_tst_mouse_right(int2_add(start, (int2) { 30, -10 }), 0);
            break;
        case 4: {
            zox_tst_waiting = "the panel to follow the drag";
            int2 at;
            if (frames < 3 || !zox_tst_ui_pointer_position(world, canvas, zox_tst_pan_panel, &at)) {
                return 0;
            }
            zox_tst_check(zox_getv(zox_tst_pan_list, ListScrollY) == -10, "dragged down 10, its scroll y is [%i]",
                zox_getv(zox_tst_pan_list, ListScrollY));
            zox_tst_check(abs(at.x - start.x - 30) <= 1 && abs(at.y - start.y + 10) <= 1,
                "dragged [30 -10], the panel moved [%i %i]", at.x - start.x, at.y - start.y);
            zox_tst_check(!zox_get_link(world, zox_tst_pan_list, PanDraggerLink), "let go, it's still dragged");
            const int2 grid_at = zox_getv(zox_tst_pan_grid, LayoutPosition);
            zox_tst_check(zox_getv(zox_tst_pan_grid, PanGridPeriod) == 24 && grid_at.x == -24 && grid_at.y == 0,
                "the grid did not keep the drag phase at zoom one");
            panel_at = at;
            zox_tst_mouse(panel_at, 0);
            zox_tst_mouse_wheel(1);
            break;
        }
        case 5:
            zox_tst_waiting = "a wheel notch to zoom in";
            zox_tst_mouse_wheel(0);
            if (zox_getv(zox_tst_pan_list, ListZoom) == 1) {
                return 0;
            }
            break;
        case 6: {
            zox_tst_waiting = "the zoomed panel laid out";
            int2 at;
            if (frames < 4 || !zox_tst_ui_pointer_position(world, canvas, zox_tst_pan_panel, &at)) {
                return 0;
            }
            zox_tst_check(zox_getv(zox_tst_pan_list, ListZoom) == 1.5f, "one notch zoomed to [%.2f], not 1.5",
                zox_getv(zox_tst_pan_list, ListZoom));
            const int2 size = zox_getv(zox_tst_pan_panel, LayoutSize);
            const int2 grid_size = zox_getv(zox_tst_pan_grid, TextureSize);
            const TextureData* grid = zox_get(zox_tst_pan_grid, TextureData);
            zox_tst_check(zox_getv(zox_tst_pan_grid, PanGridPeriod) == 36 &&
                int2_equals(grid_size, (int2) { 392, 312 }) && grid && grid->length == 392 * 312 &&
                color_equal(grid->value[196 + 156 * 392], style_outline(world, zox_id(WorkspaceSurface))),
                "the grid did not rescale with the viewport and its theme");
            zox_tst_check(size.x == 90 && size.y == 45, "the panel is [%i %i], not [90 45]", size.x, size.y);
            zox_tst_check(zox_getv(zox_tst_pan_text, TextFitFontSize) == 18, "its text's font is [%i], not 18",
                zox_getv(zox_tst_pan_text, TextFitFontSize));
            const LayoutLinePoints* line = zox_get(zox_tst_pan_line, LayoutLinePoints);
            zox_tst_check(line->end.x == 60 && line->end.y == 30, "the line ends at [%i %i], not [60 30]", line->end.x, line->end.y);
            // within 2 pixels: the list's and the panel's pointer bounds each snap to whole pixels
            zox_tst_check(abs(at.x - panel_at.x) <= 2 && abs(at.y - panel_at.y) <= 2,
                "the point under the pointer moved [%i %i] as it zoomed (panel at [%i %i], scroll [%i %i])", at.x - panel_at.x,
                at.y - panel_at.y, zox_getv(zox_tst_pan_panel, LayoutPosition).x, zox_getv(zox_tst_pan_panel, LayoutPosition).y,
                zox_getv(zox_tst_pan_list, ListScrollX), zox_getv(zox_tst_pan_list, ListScrollY));
            for (int i = 0; i < 8; i++) {
                pan_view_zoom(world, zox_tst_pan_list, 1, int2_zero);
            }
            zox_tst_check(zox_getv(zox_tst_pan_list, ListZoom) == 3, "zoomed past its last step, to [%.2f]",
                zox_getv(zox_tst_pan_list, ListZoom));
            return 1;
        }
    }
    step++;
    frames = 0;
    return 0;
}

// tst: pan_view_stick, a gamepad on a pan view its selection is in (pan_view_stick, the navigator's right stick and
//  triggers): the stick moves the view as a camera, a zoom step zooms, a selection outside one does nothing
static void zox_tst_pan_view_stick_check(ecs* world) {
    const entity list = zox_new();
    zox_setv(list, LayoutSize, ((int2) { 200, 200 }));
    make_list_pannable(world, list);
    const entity panel = zox_new();
    zox_setv(panel, LayoutPosition, ((int2) { 10, 0 }));
    zox_setv(panel, LayoutSize, ((int2) { 40, 20 }));
    zox_set_parent_non_fragment(world, panel, list);
    const entity outside = zox_new();
    zox_tst_check(get_pan_view(world, panel) == list, "the panel's pan view wasn't found");
    // a second at full right: the view moves right, its contents left (scroll x up by the speed)
    zox_tst_check(pan_view_stick(world, panel, (float2) { 1, 0 }, 0, 1.0f / 60), "a selection in a pan view did nothing");
    zox_tst_check(zox_getv(list, ListScrollX) == pan_view_stick_speed / 60, "a frame of full right stick scrolled [%i], not [%i]",
        zox_getv(list, ListScrollX), pan_view_stick_speed / 60);
    pan_view_stick(world, panel, float2_zero, 1, 1.0f / 60);
    zox_tst_check(zox_getv(list, ListZoom) == 1.5f, "a zoom step in zoomed to [%.2f]", zox_getv(list, ListZoom));
    zox_tst_check(zox_getv(panel, LayoutPosition).x == 15, "zoomed 1.5, the panel is at [%i], not 15", zox_getv(panel, LayoutPosition).x);
    zox_tst_check(!pan_view_stick(world, outside, (float2) { 1, 0 }, 1, 1.0f / 60), "a selection outside a pan view moved one");
    zox_delete(list);
    zox_delete(outside);
}
