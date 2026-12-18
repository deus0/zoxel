// tst: window_rows_fit3, a 3D window keeps its size, its rows' texts shrink to fit it (window_rows_fit,
//  list_rows_fit_width): grown to its widest row, the options window filled a headset's view
//  - a window list spawned in 3D and in 2D, each narrowed to three quarters of its width (as a resize), its layout run (Dirty)
//  - the 3D one keeps its narrowed width: its wide row cut to the room in it, that row's font smaller; every row's
//      label inside its own row, its glyphs a quarter of its height clear of each bevelled end, a slider's name and
//      value too (Fog's "[0.77]" hung past its frame on a headset)
//  - the 2D one (an antitest of the check) grows back to its widest row, as a floating window does
#define zox_tst_rows3_font 12

int zox_tst_rows3_frames = 0;
entity3 zox_tst_rows3_windows[2];   // window, list; 2D then 3D
int2 zox_tst_rows3_asked[2];
int zox_tst_rows3_full = 0;     // the 3D rows' font as spawned (shrunk to the fixture canvas)

static entity3 zox_tst_rows3_spawn(ecs* world, entity canvas, byte is3D) {
    SpawnListElement rows[] = {
        { .text = "Short", .type = list_element_type_button },
        { .text = "A row wider than this", .type = list_element_type_button },
        { .text = "A slider named long [0.77]", .type = list_element_type_slider, .value = 0.77f,
            .value_bounds = { 0, 1 } },
    };
    const byte was3D = zox_huds3D;
    zox_huds3D = is3D;
    const entity3 spawned = spawn_window_list_on(world, prefab_window, canvas, "Rows", zox_tst_rows3_font,
        zox_tst_rows3_font, (ClickEvent) { button_event_close_window }, 1, 0, 0, zox_alignment_centre, float2_half,
        byte2_single(4), NULL, rows, 3, 3);
    zox_huds3D = was3D;
    return spawned;
}

// the list's row of a label (its child with a TextData of that text)
static entity zox_tst_rows3_row(ecs* world, entity list, const char* label) {
    iter it = zox_children(world, list);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity text = zox_get_child_by_id(world, it.entities[i], zox_id(TextData));
            if (text && is_zext(zox_getm(text, TextData), label)) {
                zox_children_end(it);
                return it.entities[i];
            }
        }
    }
    return 0;
}

static byte zox_tst_window_rows_fit3_ready(ecs* world) {
    zox_tst_waiting = "the fixture canvas";
    const entity canvas = zox_tst_ui_fixture_canvas(world);
    if (!canvas) {
        return 0;
    }
    zox_tst_rows3_frames++;
    if (zox_tst_rows3_frames == 1) {
        for (byte i = 0; i < 2; i++) {
            const entity3 spawned = zox_tst_rows3_spawn(world, canvas, i);
            zox_tst_rows3_windows[i] = (entity3) { spawned.x, spawned.y, 0 };
        }
        return 0;
    }
    zox_tst_waiting = "the windows spawned";
    if (zox_tst_rows3_frames == 4) {
        for (byte i = 0; i < 2; i++) {
            const entity window = zox_tst_rows3_windows[i].x;
            const int2 size = zox_getv(window, LayoutSize);
            zox_tst_rows3_asked[i] = (int2) { size.x * 3 / 4, size.y };
            zox_setv(window, LayoutSize, zox_tst_rows3_asked[i]);
            if (i) {
                const entity row = zox_tst_rows3_row(world, zox_tst_rows3_windows[i].y, "Short");
                zox_tst_rows3_full = row ? zox_getv(zox_get_child_by_id(world, row, zox_id(TextData)), TextFontSize) : 0;
            }
            zox_add(window, Dirty);
        }
        return 0;
    }
    zox_tst_waiting = "their layouts and texts fitted";
    if (zox_tst_rows3_frames < 12) {
        return 0;
    }
    const entity window2 = zox_tst_rows3_windows[0].x, window3 = zox_tst_rows3_windows[1].x;
    const entity list3 = zox_tst_rows3_windows[1].y;
    zox_tst_check(zox_has(window3, Canvas3) && !zox_has(window2, Canvas3), "the fixture's windows aren't a 3D and a 2D one");
    const int2 size2 = zox_getv(window2, LayoutSize), size3 = zox_getv(window3, LayoutSize);
    zox_tst_check(size2.x > zox_tst_rows3_asked[0].x, "the 2D window didn't grow back to its row [%i], asked [%i]",
        size2.x, zox_tst_rows3_asked[0].x);
    zox_tst_check(int2_equals(size3, zox_tst_rows3_asked[1]), "the 3D window is [%ix%i], not kept at [%ix%i]",
        size3.x, size3.y, zox_tst_rows3_asked[1].x, zox_tst_rows3_asked[1].y);
    const int room = size3.x - 2 * zox_getv(list3, ListMargins).x;
    const entity wide = zox_tst_rows3_row(world, list3, "A row wider than this");
    const entity narrow = zox_tst_rows3_row(world, list3, "Short");
    zox_tst_check(wide && narrow, "the 3D list's rows aren't there");
    if (!wide || !narrow) {
        return 1;
    }
    const entity text = zox_get_child_by_id(world, wide, zox_id(TextData));
    const int font = zox_getv(text, TextFontSize);
    zox_log("[tst] window_rows_fit3: room [%i], wide row [%i], its font [%i] of [%i]", room, zox_getv(wide, LayoutSize).x,
        font, zox_tst_rows3_full);
    zox_tst_check(zox_getv(wide, LayoutSize).x <= room, "the wide row is [%i], wider than the room [%i]",
        zox_getv(wide, LayoutSize).x, room);
    zox_tst_check(font < zox_tst_rows3_full, "the wide row's font [%i] isn't shrunk from [%i]", font, zox_tst_rows3_full);
    // every row's label inside it, its glyphs a quarter of its height clear of each end (its padding counts)
    int rows = 0, outside = 0;
    iter it = zox_children(world, list3);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity row = it.entities[i];
            const entity label = zox_get_child_by_id(world, row, zox_id(TextData));
            if (!zox_has(row, LayoutSize) || !label) {
                continue;
            }
            rows++;
            const TextData* data = zox_get(label, TextData);
            const int2 size = zox_getv(row, LayoutSize);
            const int width = calculate_zext_size(data->value, data->length, zox_getv(label, TextFontSize),
                zox_getv(label, TextPadding), default_line_padding).x;
            zox_log("[tst] window_rows_fit3: a row [%i] wide, its label [%i] at font [%i]", size.x, width,
                zox_getv(label, TextFontSize));
            outside += width > size.x - 2 * int_max(0, size.y / 4 - zox_getv(label, TextPadding).x);
        }
    }
    zox_tst_check(rows == 3 && !outside, "[%i] of [%i] rows' labels aren't inside their rows", outside, rows);
    return 1;
}
