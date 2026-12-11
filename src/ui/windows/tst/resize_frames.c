// tst: window_resize_frames, what's drawn while each side handle drags a pixel a frame: the opposite edge stays on the
//  same pixel row (or column) in every frame, the dragged edge follows a pixel a frame, it never steps back
//  - reads back every frame (zox_frames_record) and finds the window's edges in it: down its middle column for the
//    bottom and top handles, across its middle row for the right and left ones, where the canvas's clear colour ends
//  - a window's layout is its centre and size in whole pixels, so an odd size put both its edges half way across a
//    pixel: dragged a pixel a frame its size went odd, even, odd, and the opposite edge flickered a row up and back
//  - its mesh was rebuilt a frame after its size changed and uploaded the frame after: drawn two frames behind its
//    position, the opposite edge sat a pixel off while dragged (ui layout_mesh_update_system, now zoxp_layouts)
//  - no pixel along the opposite edge changes either (a band through its border, the middle half of its length)
//  - saves resize_<side>_*.png when an edge strays (zox_tst_save_frames=1 always), logs each frame's edges to read
//  - run: bash bsh/tst.sh window_resize_frames (--vulkan)
#define zox_tst_wrf_frames 15
#define zox_tst_wrf_margin 24       // pixels outside the window its edges are looked for from

typedef struct {
    float2 anchor;      // the handle's
    int2 delta;         // a frame's drag
    const char* side;
} zox_tst_wrf_drag;

static const zox_tst_wrf_drag zox_tst_wrf_drags[] = {
    { { 0.5f, 0 }, { 0, -1 }, "bottom" },
    { { 0.5f, 1 }, { 0, 1 }, "top" },
    { { 1, 0.5f }, { 1, 0 }, "right" },
    { { 0, 0.5f }, { -1, 0 }, "left" },
};

// a frame's pixel, x from the left, y from the top
static inline const byte* zox_tst_wrf_pixel(int frame, int x, int y) {
    return &zox_frames.frames[frame][(y * zox_frames.size.x + x) * 3];
}

// the first pixel from start towards end (along a row or a column through line) that isn't start's colour, -1 none
static int zox_tst_wrf_edge(int frame, byte vertical, int line, int start, int end) {
    const int step = end > start ? 1 : -1;
    const int2 size = zox_frames.size;
    if (line < 0 || line >= (vertical ? size.x : size.y)) {
        return -1;
    }
    const int limit = vertical ? size.y : size.x;
    start = int_clamp(start, 0, limit - 1);
    end = int_clamp(end, 0, limit - 1);
    const byte* outside = vertical ? zox_tst_wrf_pixel(frame, line, start) : zox_tst_wrf_pixel(frame, start, line);
    for (int i = start; i != end; i += step) {
        const byte* pixel = vertical ? zox_tst_wrf_pixel(frame, line, i) : zox_tst_wrf_pixel(frame, i, line);
        if (zox_frames_difference(pixel, outside) > 24) {
            return i;
        }
    }
    return -1;
}

// pixels in a band along the kept edge (its border and a little inside, the middle half of its length) that differ
//  from the first frame's: a border texture stretched over a resized mesh till it's remade shows here
static int zox_tst_wrf_band(int frame, byte vertical, int kept, int inward, int line_low, int line_high) {
    int strayed = 0;
    for (int depth = -2; depth < 10; depth++) {
        const int at = kept + inward * depth;
        for (int l = line_low; l < line_high; l++) {
            const int x = vertical ? l : at, y = vertical ? at : l;
            if (x < 0 || y < 0 || x >= zox_frames.size.x || y >= zox_frames.size.y) {
                continue;
            }
            strayed += zox_frames_difference(zox_tst_wrf_pixel(frame, x, y), zox_tst_wrf_pixel(0, x, y)) > 24;
        }
    }
    return strayed;
}

// checks a recorded drag: the kept edge never moves, the dragged one steps out a pixel at most a frame, never back
static void zox_tst_wrf_check(const zox_tst_wrf_drag* drag, int2 centre, int2 size) {
    const byte vertical = drag->delta.y != 0;
    // in frame pixels (y from the top): the middle line through the window, and where its two edges are looked for
    const int line = vertical ? centre.x : zox_frames.size.y - 1 - centre.y;
    const int middle = vertical ? zox_frames.size.y - 1 - centre.y : centre.x;
    const int half = (vertical ? size.y : size.x) / 2 + zox_tst_wrf_margin;
    // the dragged edge's end of the scan: the bottom (frame rows grow down) or the right is the high end
    const byte dragged_high = (drag->delta.y < 0) || (drag->delta.x > 0);
    const int reach = half + zox_tst_wrf_frames * 2;
    char kept_log[256] = "", dragged_log[256] = "";
    int kept_first = -1, kept_moved = 0, dragged_first = -1, dragged_last = -1, back = 0, jump = 0, missing = 0;
    for (int f = 0; f < zox_frames.count; f++) {
        const int low = zox_tst_wrf_edge(f, vertical, line, middle - (dragged_high ? half : reach), middle);
        const int high = zox_tst_wrf_edge(f, vertical, line, middle + (dragged_high ? reach : half), middle);
        const int kept = dragged_high ? low : high;
        const int dragged = dragged_high ? high : low;
        if (kept < 0 || dragged < 0) {
            missing++;
            continue;
        }
        const size_t kl = strlen(kept_log), dl = strlen(dragged_log);
        snprintf(kept_log + kl, sizeof(kept_log) - kl, " %i", kept);
        snprintf(dragged_log + dl, sizeof(dragged_log) - dl, " %i", dragged);
        if (kept_first < 0) {
            kept_first = kept;
            dragged_first = dragged;
        }
        kept_moved = int_max(kept_moved, abs(kept - kept_first));
        if (dragged_last >= 0) {
            const int out = dragged_high ? dragged - dragged_last : dragged_last - dragged;
            back += out < 0;
            jump += out > 2;
        }
        dragged_last = dragged;
    }
    const int grew = dragged_first < 0 ? 0 : abs(dragged_last - dragged_first);
    // along the kept edge, the middle half of the window's length
    const int length = (vertical ? size.x : size.y) / 4;
    int band = 0;
    if (kept_first >= 0) {
        for (int f = 1; f < zox_frames.count; f++) {
            band = int_max(band, zox_tst_wrf_band(f, vertical, kept_first, dragged_high ? 1 : -1, line - length,
                line + length));
        }
    }
    zox_log("[tst] window_resize_frames: [%s] handle, [%i] frames, the opposite edge at%s", drag->side,
        zox_frames.count, kept_log);
    zox_log("[tst]     the dragged edge at%s", dragged_log);
    const byte strayed = missing || kept_moved || back || jump || band;
    if (strayed || getenv("zox_tst_save_frames")) {
        char prefix[64];
        snprintf(prefix, sizeof(prefix), "resize_%s", drag->side);
        zox_frames_save(zox_tst_path(prefix));
    }
    zox_tst_check(!missing, "dragging the [%s] side, the window's edges weren't found in [%i] frames", drag->side, missing);
    zox_tst_check(!kept_moved, "dragging the [%s] side, the opposite edge moved [%i] pixels (at%s)", drag->side,
        kept_moved, kept_log);
    zox_tst_check(!band, "dragging the [%s] side, [%i] pixels along the opposite edge changed in a frame", drag->side,
        band);
    zox_tst_check(!back && !jump, "dragging the [%s] side, its edge stepped back [%i] times, jumped [%i] (at%s)",
        drag->side, back, jump, dragged_log);
    zox_tst_check(grew >= zox_tst_wrf_frames - 3, "dragging the [%s] side, its edge moved [%i] pixels in [%i] frames",
        drag->side, grew, zox_frames.count);
}

static byte zox_tst_window_resize_frames_ready(ecs* world) {
    static int step, drag, settle;
    static entity canvas, window, handle;
    static int2 centre, size;
    zox_tst_progress(step * 100 + drag * 10 + zox_frames.count);
    switch (step) {
        case 0:
            zox_tst_waiting = "the fixture canvas";
            canvas = zox_tst_ui_fixture_canvas(world);
            if (!canvas) {
                return 0;
            }
            window = spawn_window_list_at(world, prefab_window, canvas, int2_zero, (int2) { 220, 160 },
                zox_alignment_left, float2_half, "Resize", 18, 12, byte2_single(2), 6, 1,
                (ClickEvent) { button_event_close_window }).x;
            break;
        case 1: {
            // opened and still: a few frames after its layout
            zox_tst_waiting = "the window to open, its handles";
            int count;
            handle = zox_tst_window_resize_handle(world, window, zox_tst_wrf_drags[drag].anchor, &count);
            if (!handle || zox_getv(window, LocalScale1) != 1 || settle++ < 8 ||
                !zox_tst_ui_pointer_position(world, canvas, window, &centre)) {
                return 0;
            }
            settle = 0;
            size = zox_getv(window, LayoutSize);
            zox_frames_record(1 + zox_tst_wrf_frames);
            break;
        }
        case 2:
            // the first frame is how it was, then it drags a pixel each
            zox_tst_waiting = "the frame before the drag";
            if (!zox_frames.count) {
                return 0;
            }
            zox_setv(handle, DraggingDelta, zox_tst_wrf_drags[drag].delta);
            zox_setv(handle, DraggableState, 1);
            break;
        default:
            zox_tst_waiting = "the drag's frames";
            if (zox_frames_recording()) {
                return 0;
            }
            zox_setv(handle, DraggableState, 0);
            zox_setv(handle, DraggingDelta, int2_zero);
            zox_tst_wrf_check(&zox_tst_wrf_drags[drag], centre, size);
            zox_frames_clear();
            if (++drag == sizeof(zox_tst_wrf_drags) / sizeof(zox_tst_wrf_drags[0])) {
                return 1;
            }
            step = 1;
            return 0;
    }
    step++;
    return 0;
}
