// tst: tooltip_back_to_back, a tooltip cleared then set on the very next frame shows its new text
//  - the case of 8158b738b: a Dirty the frame after another lost its Update (the old update_system), the glyph spawn
//      saw the old glyph count and left the new text hidden. Dirty is an observer tag now, that cause is gone: with the
//      glyph spawn's visibility check put back after its count check, this (and tst tooltips' sweeps) still pass
//  - links the canvas' tooltip to a stand in element showing "Abc", clears it (as a deselect does), and the frame after
//      links a second one showing "Xyz", the same length
//  - checks: it shows "Xyz", visible, with its 3 glyphs
//  - run: bash bsh/tst.sh tooltip_back_to_back
static byte zox_tst_tbb_ready(ecs* world) {
    static int step, frames;
    static entity tooltip, first, second;
    zox_tst_progress(step);
    zox_tst_waiting = "the player's canvas and its tooltip";
    const entity canvas = zox_valid(dbg_player) ? zox_get_link(world, dbg_player, CanvasLink) : 0;
    tooltip = zox_valid(canvas) ? zox_get_child_by_id(world, canvas, zox_id(Tooltip)) : 0;
    if (!zox_valid(tooltip)) {
        return 0;
    }
    frames++;
    switch (step) {
        case 0:
            first = zox_new();
            second = zox_new();
            set_tooltip_text(world, first, tooltip, "Abc");
            break;
        case 1:
            zox_tst_waiting = "the first text to show";
            if (zox_getv(tooltip, Invisible) && frames < 60) {
                return 0;
            }
            zox_tst_check(!zox_getv(tooltip, Invisible), "the first text didn't show");
            zox_unlink(world, tooltip, TooltipLink, first);
            set_entity_text(world, tooltip, "");
            break;
        case 2:
            set_tooltip_text(world, second, tooltip, "Xyz");    // the very next frame
            break;
        case 3: {
            zox_tst_waiting = "the second text to settle";
            char* text = get_zext_text(zox_get(tooltip, TextData));
            const int glyphs = zox_get_children_count_by_id(world, tooltip, zox_id(Glyph));
            // shown whole, or a 60 frame cap for the checks to say how it was left
            if (!(text && !strcmp(text, "Xyz") && !zox_getv(tooltip, Invisible) && glyphs == 3) && frames < 60) {
                free(text);
                return 0;
            }
            zox_tst_check(text && !strcmp(text, "Xyz"), "the tooltip says [%s], not [Xyz]", text ? text : "");
            zox_tst_check(!zox_getv(tooltip, Invisible) && glyphs == 3,
                "the tooltip set the frame after it cleared is hidden [%i] with [%i] glyphs, not 3",
                zox_getv(tooltip, Invisible), glyphs);
            free(text);
            break;
        }
        case 4:
            set_entity_text(world, tooltip, "");    // deselected, while its deferred link is still here
            break;
        case 5:
            set_tooltip_text(world, second, tooltip, "Xyz");
            break;
        case 6: {
            zox_tst_waiting = "the reselected text to show";
            char* text = get_zext_text(zox_get(tooltip, TextData));
            if (!(text && !strcmp(text, "Xyz") && !zox_getv(tooltip, Invisible)) && frames < 60) {
                free(text);
                return 0;
            }
            zox_tst_check(text && !strcmp(text, "Xyz") && !zox_getv(tooltip, Invisible),
                "reselecting the still-linked ui left its tooltip empty or hidden");
            free(text);
            CanvasViewport viewport;
            const entity pointer = zox_tst_mouse_pointer(world, dbg_player);
            if (!zox_valid(pointer) || !get_canvas_viewport(world, canvas, &viewport)) {
                return 0;
            }
            zox_setv(dbg_player, DeviceMode, zox_device_mode_keyboardmouse);
            zox_set_link(world, tooltip, ZeviceLink, pointer);
            zox_tst_mouse(int2_add(viewport.position, (int2) { 3, 3 }), 0);
            break;
        }
        case 7: {
            const int2 canvas_size = zox_getv(canvas, LayoutSize);
            const int2 size = zox_getv(tooltip, LayoutSize);
            const float2 anchor = zox_getv(tooltip, Anchor);
            const int2 position = zox_getv(tooltip, LayoutPosition);
            const int2 corner = { position.x + anchor.x * canvas_size.x, position.y + anchor.y * canvas_size.y };
            zox_tst_check(corner.x - size.x > 0 && corner.x <= canvas_size.x &&
                corner.y - size.y > 0 && corner.y <= canvas_size.y, "the mouse tooltip did not flip inside the canvas");
            return 1;
        }
    }
    step++;
    frames = 0;
    return 0;
}

static void zox_tst_tbb_check(ecs* world) {
    (void) world;
    zox_tst_mouse_end();
}

static byte zox_tst_tooltip_bounds_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_tooltip_bounds_check(ecs* world) {
    (void) world;
    const int2 size = { 60, 25 };
    const int2 canvas = { 150, 100 };
    zox_tst_check(int2_equals(tooltip_fit_position((int4) { 10, 10, 10, 10 }, size, canvas, 1),
        ((int2) { 72, 37 })), "the tooltip did not flip right and above the cursor");
    zox_tst_check(int2_equals(tooltip_fit_position((int4) { 145, 145, 95, 95 }, size, canvas, 1),
        ((int2) { 143, 93 })), "the tooltip did not fit left and below the cursor");
    zox_tst_check(int2_equals(tooltip_fit_position((int4) { 3, 35, 5, 20 }, size, canvas, 0),
        ((int2) { 63, 47 })), "the navigated tooltip went out of the canvas");
}

void zox_tsts_tooltip_back_to_back(ecs* world) {
    (void) world;
    zox_tst_add("tooltip_back_to_back", zox_tst_tbb_ready, zox_tst_tbb_check, 60);
    zox_tst_set_setup("tooltip_back_to_back", zox_tst_ui_setup_or(NULL), 1);
    zox_tst_add("tooltip_bounds", zox_tst_tooltip_bounds_ready, zox_tst_tooltip_bounds_check, 10);
    zox_tst_set_setup("tooltip_bounds", zox_tst_ui_setup_or(NULL), 1);
}
