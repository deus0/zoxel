// tst: window_resize_slow, a resize handle dragged a pixel a frame: the opposite edge stays (within half a pixel)
//  - the bottom side pulled down, then the right side out, 1 pixel a frame for 21 frames each
//  - its centre moved half of each change rounded down, so an odd pixel's half was lost every frame: the top edge
//    crept up as the bottom was dragged (sys/drag.c: elements2's element_drag_system)
//  - run: bash bsh/tst.sh window_resize_slow
#define zox_tst_wrs_frames 21

// twice an edge's place (its window's centre and size are whole pixels, an edge can be half way between)
static int zox_tst_wrs_edge(ecs* world, entity window, byte axis, int side) {
    const int2 position = zox_getv(window, LayoutPosition);
    const int2 size = zox_getv(window, LayoutSize);
    return axis ? 2 * position.y + side * size.y : 2 * position.x + side * size.x;
}

static byte zox_tst_window_resize_slow_ready(ecs* world) {
    static const float2 anchors[2] = { { 0.5f, 0 }, { 1, 0.5f } };     // the bottom side, the right side
    static const int2 deltas[2] = { { 0, -1 }, { 1, 0 } };
    static int step, frame, edge, drift;
    static entity canvas, window, handle;
    static int2 before;
    zox_tst_progress(step * 100 + frame);
    if (step == 0) {
        zox_tst_waiting = "the fixture canvas";
        canvas = zox_tst_ui_fixture_canvas(world);
        if (!canvas) {
            return 0;
        }
        window = spawn_window_list_at(world, prefab_window, canvas, int2_zero, (int2) { 220, 160 },
            zox_alignment_left, float2_half, "Resize", 18, 12, byte2_single(2), 6, 1,
            (ClickEvent) { button_event_close_window }).x;
        step++;
        return 0;
    }
    const int drag = (step - 1) / 2;
    if (drag == 2) {
        return 1;
    }
    // the edge opposite the handle: the top for the bottom side, the left for the right side
    const byte axis = drag == 0;
    const int side = drag == 0 ? 1 : -1;
    if (step % 2 == 1) {
        int count;
        zox_tst_waiting = "the window's resize handles";
        handle = zox_tst_window_resize_handle(world, window, anchors[drag], &count);
        if (!handle) {
            return 0;
        }
        before = zox_getv(window, LayoutSize);
        edge = zox_tst_wrs_edge(world, window, axis, side);
        drift = 0;
        frame = 0;
        zox_setv(handle, DraggingDelta, deltas[drag]);
        zox_setv(handle, DraggableState, 1);
        step++;
        return 0;
    }
    // each frame it drags a pixel further: how far the opposite edge has gone, at most
    zox_tst_waiting = "the slow resize drag";
    const int moved = abs(zox_tst_wrs_edge(world, window, axis, side) - edge);
    drift = moved > drift ? moved : drift;
    if (++frame < zox_tst_wrs_frames) {
        return 0;
    }
    zox_setv(handle, DraggableState, 0);
    zox_setv(handle, DraggingDelta, int2_zero);
    const int2 size = zox_getv(window, LayoutSize);
    const int grew = axis ? size.y - before.y : size.x - before.x;
    zox_log("[tst] window_resize_slow: [%s] side grew [%i] in [%i] frames, the opposite edge moved [%.1f] pixels at most",
        drag == 0 ? "bottom" : "right", grew, zox_tst_wrs_frames, drift * 0.5f);
    zox_tst_check(grew >= zox_tst_wrs_frames - 2, "the [%s] side grew [%i] in [%i] frames of a pixel each",
        drag == 0 ? "bottom" : "right", grew, zox_tst_wrs_frames);
    zox_tst_check(drift <= 1, "dragging the [%s] side, the opposite edge moved [%.1f] pixels",
        drag == 0 ? "bottom" : "right", drift * 0.5f);
    step++;
    return 0;
}
