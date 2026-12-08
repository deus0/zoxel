static byte zox_tst_hierarchy_big_ready(ecs* world) {
    static entity window, root, last, first_slot;
    static int step;
    const entity canvas = get_editor_canvas(world);
    if (!canvas) {
        return 0;
    }
    zox_tst_progress(step);
    if (step == 0) {
        root = zox_new();
        zox_add_ordered_children(root);
        for (int i = 0; i < 3000; i++) {
            last = zox_new();
            zox_set_parent(world, last, root);
        }
        zox_defer_begin();
        window = spawn_window_hierarchy(world, canvas, 0, root);
        zox_defer_end();
    } else {
        const entity list = zox_tst_editor_list(world, window);
        entity slots[UINT8_MAX + 1];
        const int count = get_list_children_ordered(world, list, slots, UINT8_MAX + 1);
        const int visible = zox_getv(list, ListVisible);
        zox_tst_check(count == visible + 1, "expected %i slots, got %i", visible + 1, count);
        if (step == 1) {
            const entity header = zox_get_child_by_id(world, window, zox_id(Header));
            const entity body = zox_get_child_by_id(world, window, zox_id(WindowBody));
            const entity scrollview = zox_get_link(world, window, ScrollviewLink);
            const entity bar = scrollview_vertical_bar(world, scrollview);
            CanvasViewport viewport;
            int4 h, b, s, w;
            if (!get_canvas_viewport(world, canvas, &viewport) || !zox_has(window, Position2) || !zox_has(header, Position2) ||
                !zox_has(body, Position2) || !zox_has(bar, Position2))
            {
                return 0;
            }
            w = get_element_pointer_bounds(world, &viewport, window, zox_getv(window, Position2), zox_getv(window, LayoutSize));
            h = get_element_pointer_bounds(world, &viewport, header, zox_getv(header, Position2), zox_getv(header, LayoutSize));
            b = get_element_pointer_bounds(world, &viewport, body, zox_getv(body, Position2), zox_getv(body, LayoutSize));
            s = get_element_pointer_bounds(world, &viewport, bar, zox_getv(bar, Position2), zox_getv(bar, LayoutSize));
            if (abs(h.w - w.w) > 1 || abs(b.w - h.z) > 1) {
                return 0;
            }
            const int hierarchy_count = zox_tst_hierarchy_count(world, window);
            static byte refresh_started;
            if (hierarchy_count != 3001 || zox_getv(bar, Invisible)) {
                if (!refresh_started && hierarchy_count == 1 && zox_getv(bar, Invisible)) {
                    zox_tst_check(hierarchy_count == 1 && zox_getv(bar, Invisible),
                        "the initial one-row hierarchy showed a scrollbar");
                    refresh_started = 1;
                    const double start = get_time_ms();
                    unfold_toggle(world, list, root);
                    const double elapsed = get_time_ms() - start;
                    zox_log("[tst] hierarchy_big refreshed 3001 rows in %.3f ms", elapsed);
                    zox_tst_check(elapsed < 100.0, "unfold refresh took %.3f ms", elapsed);
                }
                return 0;
            }
            zox_tst_check(!zox_getv(bar, Invisible), "the hierarchy scrollbar is hidden with [%i] rows", 3001);
            zox_tst_check(s.w <= h.z + 1 && s.x >= b.x - 1 && s.y <= b.y + 1 && s.z >= b.z - 1 && s.w <= b.w + 1,
                "the hierarchy scrollbar [%i %i %i %i] enters the header [%i %i %i %i] or leaves its body [%i %i %i %i]",
                s.x, s.y, s.z, s.w, h.x, h.y, h.z, h.w, b.x, b.y, b.z, b.w);
            first_slot = slots[0];
            zox_tst_check(zox_tst_hierarchy_count(world, window) == 3001, "expected 3001 walk rows");
            scroll_virtual_list_fraction(world, list, 1.0f);
        } else if (step == 2) {
            zox_tst_check(slots[0] == first_slot, "scroll replaced the slots");
            zox_tst_check(zox_get_link(world, slots[visible - 1], RowTargetLink) == last, "last child missing at end");
            unfold_toggle(world, list, root);
        } else {
            zox_tst_check(zox_tst_hierarchy_count(world, window) == 1, "expected one folded row");
            zox_tst_check(zox_get_link(world, slots[0], RowTargetLink) == root, "folded root missing");
            zox_tst_check(zox_getv(slots[1], Invisible), "unlinked slot still visible");
            return 1;
        }
    }
    step++;
    return 0;
}
