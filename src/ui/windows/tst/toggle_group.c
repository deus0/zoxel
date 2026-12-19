// tst: toggle_group, a toggle's panel shown while it's on, hidden while it's off, its window fitting the rows shown
//  (elements2/fun/toggle_group.c)
//  - a window whose body lists its rows and fits them (ListFit, ListResizesParent, as the stat bars'): a toggle, its
//    panel of 3 rows (toggle_group_add) and a row after them
//  - clicked off (its ActiveState, as toggle_event_event sets it): the 3 rows hidden (ListHidden, Invisible), the
//    window shorter by them, the row after them where the first panel row was
//  - clicked on: the rows shown, the window and the row after back where they were
//  - run: bash bsh/tst.sh toggle_group
#define zox_tst_tg_panel 3

static entity zox_tst_tg_row(ecs* world, entity body, const char* text, int index) {
    const entity row = spawn_button(world, prefab_button, body, text, int2_zero, int2_zero, float2_half,
        zox_alignment_centre, 12, byte2_single(4), style_fill(world, zox_id(Button)), style_outline(world, zox_id(Button)),
        style_font(world, zox_id(Button)), style_font_outline(world, zox_id(Button))).x;
    zox_setv(row, ChildIndex, index);
    return row;
}

// how many of the panel's rows are hidden (ListHidden and Invisible) and shown (neither)
static void zox_tst_tg_count(ecs* world, const entity* panel, int* hidden, int* shown) {
    *hidden = *shown = 0;
    for (int i = 0; i < zox_tst_tg_panel; i++) {
        const byte listed = !zox_has(panel[i], ListHidden), invisible = zox_getv(panel[i], Invisible);
        *hidden += !listed && invisible;
        *shown += listed && !invisible;
    }
}

// a row's distance down from its list's top (the list's centre moves as it fits its rows)
static int zox_tst_tg_down(ecs* world, entity row) {
    return zox_getv(zox_get_parent(world, row), LayoutSize).y / 2 - zox_getv(row, LayoutPosition).y;
}

static byte zox_tst_toggle_group_ready(ecs* world) {
    static int step, frames, height, after_y, first_y;
    static entity canvas, window, toggle, after;
    static entity panel[zox_tst_tg_panel];
    int hidden, shown;
    zox_tst_progress(step);
    frames++;
    switch (step) {
        case 0: {
            zox_tst_waiting = "the fixture canvas";
            canvas = zox_tst_ui_fixture_canvas(world);
            if (!canvas) {
                return 0;
            }
            const entity3 e3 = spawn_window(world, prefab_window, prefab_body, "Group", canvas, int2_zero,
                (int2) { 200, 200 }, float2_half, 12, byte2_single(4), NULL);
            window = e3.x;
            const entity body = e3.z;
            zox_setv(body, ListPadding, ((byte2) { 0, 4 }));
            zox_setv(body, ListMargins, ((byte2) { 4, 4 }));
            zox_setv(body, ListStart, 0);
            zox_setv(body, ListAlignment, zox_alignment_centre);
            zox_add(body, ListFit);
            zox_add(body, ListResizesParent);
            zox_add(body, ListPositionDirty);
            const LayoutParentData root = { .e = canvas }, parent = { .e = body };
            toggle = spawn_toggle(world, root, parent, (ElementSpawnData) { .prefab = prefab_button, .anchor = float2_half },
                (SpawnTextData) { .text = "Effects", .font_size = 12, .margins = byte2_single(4), .font_resolution = 12,
                    .font_fill_color = style_font(world, zox_id(Button)),
                    .font_outline_color = style_font_outline(world, zox_id(Button)) },
                (SpawnButtonData) { .prefab_text = prefab_text, .fill = style_fill(world, zox_id(Button)),
                    .outline = style_outline(world, zox_id(Button)) }, 1);
            zox_setv(toggle, ChildIndex, 0);
            const char* names[zox_tst_tg_panel] = { "Bloom", "Outlines", "Vignette" };
            for (int i = 0; i < zox_tst_tg_panel; i++) {
                panel[i] = zox_tst_tg_row(world, body, names[i], 1 + i);
                toggle_group_add(world, toggle, panel[i]);
            }
            after = zox_tst_tg_row(world, body, "Fog", 1 + zox_tst_tg_panel);
            toggle_group_show(world, toggle, 1);
            break;
        }
        case 1:
            zox_tst_waiting = "the window laid out, its rows under the toggle";
            zox_tst_tg_count(world, panel, &hidden, &shown);
            if (shown != zox_tst_tg_panel || zox_getv(after, LayoutPosition).y >= zox_getv(panel[2], LayoutPosition).y ||
                zox_getv(panel[0], LayoutPosition).y >= zox_getv(toggle, LayoutPosition).y || frames < 4) {
                return 0;
            }
            zox_tst_check(zox_get_links_count(world, toggle, ToggleGroupLinks) == zox_tst_tg_panel && zox_has(toggle, ToggleGroup),
                "the toggle links [%i] rows, not its panel's [%i]", zox_get_links_count(world, toggle, ToggleGroupLinks),
                zox_tst_tg_panel);
            zox_tst_check(zox_getv(panel[0], ListIndent) == 1, "a panel row isn't indented under its toggle");
            height = zox_getv(window, LayoutSize).y;
            after_y = zox_tst_tg_down(world, after);
            first_y = zox_tst_tg_down(world, panel[0]);
            // clicked off, as toggle_event_event does
            zox_setv(toggle, ActiveState, 0);
            zox_add(toggle, ActiveStateDirty);
            break;
        case 2: {
            zox_tst_waiting = "the panel hidden, the window shrunk";
            zox_tst_tg_count(world, panel, &hidden, &shown);
            const int now = zox_getv(window, LayoutSize).y;
            if ((hidden != zox_tst_tg_panel || now >= height || zox_tst_tg_down(world, after) == after_y) &&
                frames < 30) {
                return 0;
            }
            const int panel_height = zox_tst_tg_panel * (zox_getv(panel[0], LayoutSize).y + 4);
            zox_tst_check(hidden == zox_tst_tg_panel, "clicked off, [%i] of its [%i] rows hidden", hidden, zox_tst_tg_panel);
            zox_tst_check(abs(height - now - panel_height) <= 1, "clicked off, the window [%i] high, not [%i] (its rows gone)",
                now, height - panel_height);
            zox_tst_check(abs(zox_tst_tg_down(world, after) - first_y) <= 1,
                "clicked off, the row after the panel [%i] down its list, not up where its first row was [%i]",
                zox_tst_tg_down(world, after), first_y);
            zox_setv(toggle, ActiveState, 1);
            zox_add(toggle, ActiveStateDirty);
            break;
        }
        case 3: {
            zox_tst_waiting = "the panel shown again, the window grown back";
            zox_tst_tg_count(world, panel, &hidden, &shown);
            const int now = zox_getv(window, LayoutSize).y;
            if ((shown != zox_tst_tg_panel || now != height || zox_tst_tg_down(world, after) != after_y) && frames < 30) {
                return 0;
            }
            zox_tst_check(shown == zox_tst_tg_panel, "clicked on, [%i] of its [%i] rows shown", shown, zox_tst_tg_panel);
            zox_tst_check(now == height, "clicked on, the window [%i] high, not back to [%i]", now, height);
            zox_tst_check(zox_tst_tg_down(world, after) == after_y, "clicked on, the row after the panel [%i] down, not [%i]",
                zox_tst_tg_down(world, after), after_y);
            return 1;
        }
    }
    step++;
    frames = 0;
    return 0;
}
