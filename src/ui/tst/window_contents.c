// tst: window_contents_resize, what's in a window follows it as it's resized by its handles (sys/layout.c sizes its
//  body; layouts' anchor_size_children_system, elements2's scale_to_fit_system, render textures' FixToLayout)
//  - a fill window: its body's child sized from it (AnchorSize 3/4, as a map's view) widened with it
//  - a fit window (ScaleToFit, as the id card and the mirror): a square frame, a render frame in it filming a cube, and
//      a fitted text; narrowed by a quarter, all scale by 3/4 (the frame, the render frame, its texture and camera,
//      the text's font), then widened back to their spawn sizes (no drift)
//  - saves tst/ui/window_contents_resize/window_contents_before.bmp and _after.bmp to look at
//  - run: bash bsh/tst.sh window_contents_resize
#define zox_tst_wc_body (int2) { 160, 120 }
#define zox_tst_wc_frame 80
#define zox_tst_wc_view 72
#define zox_tst_wc_font 16

static entity zox_tst_wc_fill, zox_tst_wc_fill_child, zox_tst_wc_fit, zox_tst_wc_frame_e, zox_tst_wc_view_e, zox_tst_wc_text;

// a drag of a window's right side handle by dx, 1 once its size changed (the handle let go)
static byte zox_tst_wc_drag(ecs* world, entity window, int dx, byte* started, int2* before) {
    int count;
    const entity handle = zox_tst_window_resize_handle(world, window, (float2) { 1, 0.5f }, &count);
    if (!handle) {
        return 0;
    }
    if (!*started) {
        *before = zox_getv(window, LayoutSize);
        zox_setv(handle, DraggingDelta, ((int2) { dx, 0 }));
        zox_setv(handle, DraggableState, 1);
        *started = 1;
        return 0;
    }
    if (int2_equals(zox_getv(window, LayoutSize), *before)) {
        return 0;
    }
    zox_setv(handle, DraggableState, 0);
    zox_setv(handle, DraggingDelta, int2_zero);
    *started = 0;
    return 1;
}

// its text's glyphs spawned at its font (a new font respawns them: text_fit_system), each its font's size, uploaded
static byte zox_tst_wc_glyphs(ecs* world) {
    int count = 0;
    iter it = zox_children(world, zox_tst_wc_text);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], Glyph) && zox_has(it.entities[i], LayoutSize) &&
                zox_getv(it.entities[i], LayoutSize).y == zox_getv(zox_tst_wc_text, TextFontSize) &&
                zox_getv(it.entities[i], TextureGPULink)) {
                count++;
            }
        }
    }
    return count == 3;
}

// the fit window's contents at zoom: the frame, the render frame, its texture and camera, the text's font
static byte zox_tst_wc_fitted(ecs* world, float zoom) {
    const int frame = (int) roundf(zox_tst_wc_frame * zoom), view = (int) roundf(zox_tst_wc_view * zoom);
    const entity camera = zox_get_link(world, zox_tst_wc_view_e, CameraLink);
    return zox_getv(zox_tst_wc_frame_e, LayoutSize).x == frame && zox_getv(zox_tst_wc_view_e, LayoutSize).x == view &&
        int2_equals(zox_getv(zox_tst_wc_view_e, TextureSize), int2_single(view)) && zox_valid(camera) &&
        int2_equals(zox_getv(camera, PixelSize), int2_single(view)) &&
        zox_getv(zox_tst_wc_text, TextFontSize) == (int) roundf(zox_tst_wc_font * zoom);
}

static void zox_tst_wc_check_fit(ecs* world, float zoom, const char* when) {
    const entity camera = zox_get_link(world, zox_tst_wc_view_e, CameraLink);
    const int2 texture = zox_getv(zox_tst_wc_view_e, TextureSize);
    const int2 pixels = zox_valid(camera) ? zox_getv(camera, PixelSize) : int2_zero;
    zox_tst_check(zox_tst_wc_fitted(world, zoom), "%s: wants all at %.2f, the frame [%i] (%i), the render frame [%i] (%i) "
        "its texture [%ix%i] its camera [%ix%i], the font [%i] (%i)", when, zoom,
        zox_getv(zox_tst_wc_frame_e, LayoutSize).x, (int) roundf(zox_tst_wc_frame * zoom),
        zox_getv(zox_tst_wc_view_e, LayoutSize).x, (int) roundf(zox_tst_wc_view * zoom), texture.x, texture.y, pixels.x,
        pixels.y, zox_getv(zox_tst_wc_text, TextFontSize), (int) roundf(zox_tst_wc_font * zoom));
}

static byte zox_tst_window_contents_ready(ecs* world) {
    static int step;
    static byte started;
    static int2 before;
    zox_tst_progress(step);
    switch (step) {
        case 0: {
            zox_tst_waiting = "the fixture canvas";
            const entity canvas = zox_tst_ui_fixture_canvas(world);
            if (!canvas) {
                return 0;
            }
            const int2 body = zox_tst_wc_body;
            const entity3 fill = spawn_window(world, prefab_window, prefab_body, "Fill", canvas, (int2) { -120, 0 },
                body, float2_half, 12, byte2_single(4), NULL);
            zox_tst_wc_fill = fill.x;
            zox_tst_wc_fill_child = spawn_uic(world, prefab_frame, fill.z, float2_half, int2_zero, (int2) { 120, 90 },
                (int2) { 120, 90 }, color_white, color_black);
            zox_setv(zox_tst_wc_fill_child, AnchorSize, ((float2) { 0.75f, 0.75f }));
            const entity3 fit = spawn_window(world, prefab_window, prefab_body, "Fit", canvas, (int2) { 120, 0 }, body,
                float2_half, 12, byte2_single(4), NULL);
            zox_tst_wc_fit = fit.x;
            const int frame = zox_tst_wc_frame;
            zox_tst_wc_frame_e = spawn_uic(world, prefab_frame, fit.z, float2_half, (int2) { -30, 0 }, int2_single(frame),
                int2_single(frame), color_white, color_black);
            const float3 at = { 0, 1000, 0 };
            const entity cube = spawn_cube(world, prefab_cube, at, 0.5f);
            zox_setv(cube, Color, ((color) { 220, 40, 40, 255 }));
            zox_tst_wc_view_e = spawn_render_frame_at(world, zox_tst_wc_frame_e, float2_half, int2_zero,
                int2_single(zox_tst_wc_view), cube, at, 0.9f);
            zox_set_parent(world, cube, zox_tst_wc_view_e);
            zox_tst_wc_text = spawn_text(world, prefab_text, fit.z, (int2) { 40, 0 }, float2_half, zox_tst_wc_font,
                zox_alignment_centre, byte2_single(2), "fit", color_white, color_black);
            zox_add(zox_tst_wc_text, TextFit);
            zox_setv(zox_tst_wc_text, TextFitFontSize, zox_tst_wc_font);
            zox_setv(zox_tst_wc_text, TextFitWidth, 0);
            scale_to_fit_add(world, fit.z, body);
            step++;
            return 0;
        }
        case 1:
            zox_tst_waiting = "the render frame's texture made and the windows drawn";
            if (!zox_getv(zox_tst_wc_view_e, TextureGPULink) || zox_has(zox_tst_wc_view_e, RenderTextureDirty) ||
                !zox_tst_wc_glyphs(world) || !zox_tst_ui_drawn(world)) {
                return 0;
            }
            zox_tst_wc_check_fit(world, 1, "spawned");
            zox_tst_ui_capture("window_contents_before.bmp");
            step++;
            return 0;
        case 2:
            zox_tst_waiting = "the before screenshot, then the fill window widened by 80";
            if (zox_screenshot_request[0] || !zox_tst_wc_drag(world, zox_tst_wc_fill, 80, &started, &before)) {
                return 0;
            }
            step++;
            return 0;
        case 3: {
            zox_tst_waiting = "the fill window's child 3/4 of its body";
            const entity body = zox_get_child_by_id(world, zox_tst_wc_fill, zox_id(WindowBody));
            const int2 size = zox_getv(body, LayoutSize);
            const int2 wants = { (int) ceil(size.x * 0.75f), (int) ceil(size.y * 0.75f) };
            if (size.x != zox_tst_wc_body.x + 80 || !int2_equals(zox_getv(zox_tst_wc_fill_child, LayoutSize), wants)) {
                return 0;
            }
            step++;
            return 0;
        }
        case 4:
            zox_tst_waiting = "the fit window narrowed by a quarter";
            if (!zox_tst_wc_drag(world, zox_tst_wc_fit, -zox_tst_wc_body.x / 4, &started, &before)) {
                return 0;
            }
            step++;
            return 0;
        case 5:
            zox_tst_waiting = "the fit window's contents at 3/4, the render frame's texture resized, all drawn";
            if (!zox_tst_wc_fitted(world, 0.75f) || !zox_tst_wc_glyphs(world) || !zox_tst_ui_drawn(world)) {
                return 0;
            }
            zox_tst_ui_capture("window_contents_after.bmp");
            step++;
            return 0;
        case 6:
            zox_tst_waiting = "the after screenshot, then the fit window widened back";
            if (zox_screenshot_request[0] || !zox_tst_wc_drag(world, zox_tst_wc_fit, zox_tst_wc_body.x / 4, &started, &before)) {
                return 0;
            }
            step++;
            return 0;
        case 7:
            zox_tst_waiting = "the fit window's contents back at their spawn sizes";
            return zox_tst_wc_fitted(world, 1);
    }
    return 1;
}

static void zox_tst_window_contents_check(ecs* world) {
    zox_tst_ui_fixture_check(world);
    const int2 body = zox_getv(zox_get_child_by_id(world, zox_tst_wc_fill, zox_id(WindowBody)), LayoutSize);
    const int2 child = zox_getv(zox_tst_wc_fill_child, LayoutSize);
    zox_tst_check(child.x == (int) ceil(body.x * 0.75f) && child.y == (int) ceil(body.y * 0.75f),
        "the fill window's child is [%ix%i], not 3/4 of its [%ix%i] body", child.x, child.y, body.x, body.y);
    zox_tst_wc_check_fit(world, 1, "widened back");
}
