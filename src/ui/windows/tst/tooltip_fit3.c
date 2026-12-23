// tst: tooltip_fit3, a 3D window's tooltip fits its text: every glyph within its background (a part's tooltip,
//  "[Thigh] - Slot ...", read as cut at its right edge on the simulator walkthrough)
//  - a 3D window list, its tooltip given a part's two lines for its first row; once laid out, each glyph's edges
//      (its centre and size in the window's plane) inside the tooltip's

int zox_tst_tipfit3_frames = 0;
entity zox_tst_tipfit3_window = 0;
entity zox_tst_tipfit3_tooltip = 0;

static byte zox_tst_tooltip_fit3_ready(ecs* world) {
    zox_tst_waiting = "the fixture canvas";
    const entity fixture = zox_tst_ui_fixture_canvas(world);
    if (!fixture) {
        return 0;
    }
    if (!zox_tst_tipfit3_window) {
        SpawnListElement rows[2] = { { .text = "One", .type = list_element_type_button }, { .text = "Two", .type = list_element_type_button } };
        const byte was3D = zox_huds3D;
        zox_huds3D = 1;
        const entity3 spawned = spawn_window_list_on(world, prefab_window, fixture, "Tip", 12, 12,
            (ClickEvent) { button_event_close_window }, 1, 0, 0, zox_alignment_centre, float2_half, byte2_single(4),
            NULL, rows, 2, 2);
        zox_huds3D = was3D;
        zox_tst_tipfit3_window = spawned.x;
        zox_tst_tipfit3_tooltip = zox_get_child_by_id(world, spawned.x, zox_id(Tooltip));
        const entity row = zox_get_child_by_id(world, spawned.y, zox_id(Button));
        if (zox_valid(zox_tst_tipfit3_tooltip) && zox_valid(row)) {
            zox_setv(row, SelectState, zox_state_select_idle);    // kept selected: its tooltip stays
            set_tooltip_text(world, row, zox_tst_tipfit3_tooltip, "[Thigh]\n- Slot [Right Thigh]+\n");
        }
    }
    zox_tst_waiting = "its tooltip's glyphs placed";
    return ++zox_tst_tipfit3_frames >= 10;
}

static void zox_tst_tooltip_fit3_check(ecs* world) {
    const entity window = zox_tst_tipfit3_window;
    const entity tooltip = zox_tst_tipfit3_tooltip;
    zox_tst_check(zox_valid(tooltip), "the 3D window has no tooltip");
    if (!zox_valid(tooltip)) {
        return;
    }
    const float metres = zox_getv(window, Scale1) / zox_getv(window, LayoutSize).y;
    const float4 turn = quaternion_inverse(zox_getv(window, Rotation3D));
    const float3 centre = float4_rotate_float3(turn, zox_getv(tooltip, Position3D));
    const float2 half = float2_multiply_float(int2_to_float2(zox_getv(tooltip, LayoutSize)), 0.5f * metres);
    int glyphs = 0, outside = 0;
    iter it = zox_children(world, tooltip);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity glyph = it.entities[i];
            if (!zox_has(glyph, Element3) || !zox_has(glyph, LayoutSize)) {
                continue;
            }
            glyphs++;
            const float3 at = float3_sub(float4_rotate_float3(turn, zox_getv(glyph, Position3D)), centre);
            const float2 size = float2_multiply_float(int2_to_float2(zox_getv(glyph, LayoutSize)), 0.5f * metres);
            if (at.x - size.x < -half.x - metres || at.x + size.x > half.x + metres ||
                at.y - size.y < -half.y - metres || at.y + size.y > half.y + metres) {
                outside++;
                zox_log("[tst] tooltip_fit3: a glyph at [%.1f %.1f] pixels, its tooltip [%.1f %.1f] from its centre",
                    at.x / metres, at.y / metres, half.x / metres, half.y / metres);
            }
        }
    }
    zox_tst_check(glyphs >= 20, "the tooltip has [%i] glyphs", glyphs);
    zox_tst_check(!outside, "[%i] of its [%i] glyphs are past its edges", outside, glyphs);
}
