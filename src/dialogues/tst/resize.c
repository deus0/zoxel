// tst: dialogue_resize, a dialogue window resized keeps its speech inside it (eve/layout.c dialogue_ui_layout_event)
//  - a dialogue window on the fixture canvas, a long line said in it (a speech node of its own, typed out whole)
//  - the line wrapped to the laid out window first, then its right side dragged in: the text's box fits its body
//      inside its margins, the line wrapped again to it (as dialogue_text_wrap wraps it there), drawn inside the body
//  - before: the text kept its spawn place and wrap, it ran past the window's right edge
//  - run: bash bsh/tst.sh dialogue_resize
// short words: the fixture's window shows two lines, long ones wrap and cut the same at any width
static const char* zox_tst_dresize_line = "go up the hill to the old oak by the mill and wait for me there at dusk, "
    "we go on at dawn";

static entity zox_tst_dresize_handle(ecs* world, entity window, float2 anchor) {
    iter it = zox_children(world, window);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_has(it.entities[i], WindowResizeHandle) && float2_equals(zox_getv(it.entities[i], Anchor), anchor)) {
                zox_children_end(it);
                return it.entities[i];
            }
        }
    }
    return 0;
}

static byte zox_tst_dialogue_resize_ready(ecs* world) {
    static int step;
    static double began;      // the step, by the clock
    static entity canvas, window, text, handle;
    static int2 before;
    zox_tst_progress(step);
    switch (step) {
        case 0:
            zox_tst_waiting = "the fixture canvas";
            canvas = zox_tst_ui_fixture_canvas(world);
            if (!canvas) {
                return 0;
            }
            window = spawn_dialogue_ui(world, canvas, 0, 0);
            break;
        case 1: {
            zox_tst_waiting = "the dialogue's text and resize handle, its text's box fit to its laid out body";
            text = zox_get_link(world, window, DialogueLabel);
            handle = zox_tst_dresize_handle(world, window, (float2) { 1, 0.5f });
            const entity body = zox_get_child_by_id(world, window, zox_id(WindowBody));
            if (!zox_valid(text) || !handle || !zox_valid(body) || !zox_has(text, LayoutSize)) {
                return 0;
            }
            const int margin = dialogue_text_margin * ui_scale;
            const int2 body_size = zox_getv(body, LayoutSize);
            if (body_size.x <= 2 * margin || zox_getv(text, LayoutSize).x != body_size.x - 2 * margin) {
                return 0;
            }
            // a speech node of its own, its line said whole, wrapped to the window before it's resized
            const entity node = zox_new();
            zox_add(node, SpeechNode);
            set_DialogueText(world, node, zox_tst_dresize_line);
            const entity process = zox_new();
            zox_set_link(world, process, CurrentNodeLink, node);
            zox_set_link(world, window, DialogueProcess, process);
            char wrapped[512];
            dialogue_text_wrap(world, text, zox_getv(text, LayoutSize), zox_tst_dresize_line, wrapped, sizeof(wrapped));
            set_TargetText(world, text, wrapped);
            TextData* data = zox_getm(text, TextData);
            set_zext_cut(data, wrapped, strlen(wrapped));
            zox_add(text, Refresh);
            break;
        }
        case 2:
            zox_tst_waiting = "the line wrapped to the window's width";
            zox_tst_check(text_columns(world, text) > 8, "the dialogue's text fits only [%i] columns before its resize",
                text_columns(world, text));
            before = zox_getv(window, LayoutSize);
            zox_setv(handle, DraggingDelta, ((int2) { -before.x / 2, 0 }));
            zox_setv(handle, DraggableState, 1);
            break;
        case 3:
            zox_tst_waiting = "the window narrowed";
            zox_setv(handle, DraggableState, 0);
            zox_setv(handle, DraggingDelta, int2_zero);
            if (zox_getv(window, LayoutSize).x == before.x) {
                return 0;
            }
            break;
        case 4: {
            zox_tst_waiting = "the resized text and body to finish laying out";
            const entity body = zox_get_child_by_id(world, window, zox_id(WindowBody));
            const int2 body_size = zox_getv(body, LayoutSize);
            const int2 box = zox_getv(text, LayoutSize);
            const int margin = dialogue_text_margin * ui_scale;     // as its spawn's, ui_scale a float
            const char* said = zox_getv(text, TargetText);
            char wrapped[512];   // the line as its box now wraps it
            dialogue_text_wrap(world, text, zox_getv(text, LayoutSize), zox_tst_dresize_line, wrapped, sizeof(wrapped));
            const byte rewrapped = said && said[0] && !strcmp(said, wrapped);
            CanvasViewport viewport;
            byte inside = 0;
            if (get_canvas_viewport(world, canvas, &viewport)) {
                const int4 t = get_element_pointer_bounds(world, &viewport, text, zox_getv(text, Position2), box);
                const int4 b = get_element_pointer_bounds(world, &viewport, body, zox_getv(body, Position2), body_size);
                inside = t.x >= b.x && t.y <= b.y && t.z >= b.z && t.w <= b.w;
            }
            // laid out and wrapped again, or 5 seconds for the checks to say which isn't
            if ((box.x != body_size.x - 2 * margin || box.y != body_size.y - 2 * margin || !rewrapped || !inside) &&
                zox_current_time - began < 5) {
                return 0;
            }
            zox_tst_check(box.x == body_size.x - 2 * margin && box.y == body_size.y - 2 * margin,
                "the text's box [%ix%i] doesn't fit the [%ix%i] body inside its margins", box.x, box.y, body_size.x,
                body_size.y);
            zox_tst_check(rewrapped, "the line isn't wrapped to its [%i] column box: [%s], not [%s]",
                text_columns(world, text), said, wrapped);
            if (get_canvas_viewport(world, canvas, &viewport)) {
                const int4 t = get_element_pointer_bounds(world, &viewport, text, zox_getv(text, Position2), box);
                const int4 b = get_element_pointer_bounds(world, &viewport, body, zox_getv(body, Position2), body_size);
                zox_tst_check(t.x >= b.x && t.y <= b.y && t.z >= b.z && t.w <= b.w,
                    "the text [%i %i %i %i] isn't inside its body [%i %i %i %i]", t.x, t.y, t.z, t.w, b.x, b.y, b.z, b.w);
            }
            return 1;
        }
    }
    step++;
    began = zox_current_time;
    return 0;
}
