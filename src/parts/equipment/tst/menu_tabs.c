// tst: parts_tabs, Gear and Body are explicitly positioned pages on one parts window, switched by their tab buttons
static entity zox_tst_parts_tab_button(ecs* world, entity e, int index) {
    if (zox_has(e, TabButton) && zox_getv(e, ChildIndex) == index) {
        return e;
    }
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity found = zox_tst_parts_tab_button(world, it.entities[i], index);
            if (found) {
                return found;
            }
        }
    }
    return 0;
}

static int zox_tst_parts_visible_icons(ecs* world, entity view) {
    const entity grid = zox_valid(view) ? zox_get_link(world, view, ListUILink) : 0;
    int visible = 0;
    iter it = zox_children(world, grid);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            entity icons[zox_children_capacity];
            const uint count = zox_get_children(world, it.entities[i], icons, zox_children_capacity);
            for (uint j = 0; j < count; j++) {
                visible += zox_has(icons[j], DataUI) && !zox_has(icons[j], Invisible);
            }
        }
    }
    return visible;
}

static byte zox_tst_parts_page_drawn(ecs* world, entity view) {
    const entity content = zox_valid(view) ? zox_get_link(world, view, ListUILink) : 0;
    int found = 0;
    iter it = zox_children(world, content);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity icon = zox_get_child_by_id(world, it.entities[i], zox_id(Icon));
            if (!zox_valid(icon)) {
                continue;
            }
            found++;
            if (zox_has(icon, Invisible) || !zox_getv(icon, TextureGPULink) || zox_has(icon, TextureDirty) ||
                zox_has(icon, MeshDirty) || zox_has(icon, Initialize) || zox_has(icon, PreInitialize))
            {
                return 0;
            }
        }
    }
    const entity bars[2] = {
        zox_get_child_by_id(world, view, zox_id(Scrollbar)),
        zox_get_child_by_id(world, view, zox_id(HorizontalScrollbar))
    };
    for (byte i = 0; i < 2; i++) {
        const entity bar = bars[i];
        if (!zox_valid(bar) || zox_has(bar, Invisible)) {
            continue;
        }
        const entity handle = zox_get_child_by_id(world, bar, zox_id(ScrollbarHandle));
        if (!zox_getv(bar, TextureGPULink) || zox_has(bar, TextureDirty) || zox_has(bar, MeshDirty) ||
            !zox_valid(handle) || !zox_getv(handle, TextureGPULink) || zox_has(handle, TextureDirty) ||
            zox_has(handle, MeshDirty))
        {
            return 0;
        }
    }
    return found > 0;
}

static int zox_tst_parts_frame_count(ecs* world, entity view, entity frame_id) {
    const entity grid = zox_valid(view) ? zox_get_link(world, view, ListUILink) : 0;
    int count = 0;
    iter it = zox_children(world, grid);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            count += zox_has_id(it.entities[i], frame_id);
        }
    }
    return count;
}

static entity zox_tst_parts_icon(ecs* world, entity view, int index) {
    const entity grid = zox_valid(view) ? zox_get_link(world, view, ListUILink) : 0;
    iter it = zox_children(world, grid);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (zox_getv(it.entities[i], ChildIndex) == index) {
                return zox_get_child_by_id(world, it.entities[i], zox_id(Icon));
            }
        }
    }
    return 0;
}

static byte zox_tst_parts_tabs_ready(ecs* world) {
    static int stage;
    static entity window, old_window, gear_view, body_view, detach_slot, detach_hand;
    static byte body_captured, body_scrolled, body_end_captured, gear_captured, reopened_captured;
    zox_tst_progress(stage);
    static char waiting[256];
    snprintf(waiting, sizeof(waiting), "parts tabs stage [%i], body icons [%i], gear icons [%i], window [%i]", stage,
        zox_tst_parts_visible_icons(world, body_view), zox_tst_parts_visible_icons(world, gear_view), zox_valid(window));
    zox_tst_waiting = waiting;
    if (stage == 0) {
        const entity canvas = zox_tst_ui_fixture_canvas(world);
        if (!canvas) {
            zox_tst_waiting = "the parts fixture canvas";
            return 0;
        }
        spawn_taskbar(world, canvas);
        const entity character = zox_new();
        zox_add(character, Character3);
        zox_link(world, character, PlayerLink, dbg_player);
        const entity root = zox_new();
        zox_add(root, Body);
        zox_set_unique_name(root, "Body");
        zox_set_parent_non_fragment(world, root, character);
        for (byte i = 0; i < 2; i++) {
            const entity gear = zox_new();
            zox_add(gear, Slot);
            zox_add(gear, EquipSlot);
            zox_setv(gear, SlotType, i ? zox_slot_shirt : zox_slot_hat);
            set_TooltipText(world, gear, slot_type_name(i ? zox_slot_shirt : zox_slot_hat));
            zox_set_parent_non_fragment(world, gear, root);
        }
        const byte3 body_points[] = {
            { 0, 5, 0 }, { 0, 9, 0 }, { 0, 3, 0 },
            { -2, 7, 0 }, { -3, 6, 0 }, { -3, 5, 0 }, { -3, 4, 0 },
            { 2, 7, 0 }, { 3, 6, 0 }, { 3, 5, 0 }, { 3, 4, 0 },
            { -1, 2, 0 }, { -1, 1, 0 }, { -1, 0, 0 },
            { 1, 2, 0 }, { 1, 1, 0 }, { 1, 0, 0 }
        };
        const byte body_parents[] = { 0, 0, 0, 0, 3, 4, 5, 0, 7, 8, 9, 2, 11, 12, 2, 14, 15 };
        entity body_slots[17];
        for (byte i = 0; i < 17; i++) {
            const entity body = zox_new();
            body_slots[i] = body;
            zox_add(body, Slot);
            zox_add(body, BodySlot);
            zox_setv(body, SlotType, i);
            zox_setv(body, PartPosition, body_points[i]);
            set_TooltipText(world, body, slot_type_name(i));
            zox_set_parent_non_fragment(world, body, body_parents[i] == i ? root : body_slots[body_parents[i]]);
            const entity part = zox_new();
            zox_add(part, BodyPart);
            zox_set_link(world, body, DataLink, part);
        }
        detach_slot = body_slots[4];
        detach_hand = body_slots[10];
        zox_link(world, dbg_player, CharacterLink, character);
        zox_link(world, dbg_player, CanvasLink, canvas);
        stage++;
        return 0;
    }
    if (stage == 1 && !window) {
        window = spawn_player_menu_body(world, dbg_player);
        if (!window) {
            zox_tst_check(0, "the parts window did not spawn");
            return 1;
        }
        stage++;
        return 0;
    }
    if (stage >= 4) {
        if (stage == 5) {
            if (zox_valid(old_window) || zox_get_link(world, dbg_player, PartsWindowLink)) {
                return 0;
            }
            window = spawn_player_menu_body(world, dbg_player);
            stage++;
            return 0;
        }
        const entity current = zox_get_link(world, dbg_player, PartsWindowLink);
        const entity body_button = zox_tst_parts_tab_button(world, current, 0);
        const entity body_grid = zox_valid(body_button) ? zox_getv(body_button, Target) : 0;
        const int remaining = zox_tst_parts_frame_count(world, body_grid, zox_id(BodyFrame));
        snprintf(waiting, sizeof(waiting), "Parts stage [%i], [%i] body slots of [15] expected", stage, remaining);
        zox_tst_waiting = waiting;
        if (remaining != 15 || (stage != 4 && !zox_tst_parts_page_drawn(world, body_grid))) {
            return 0;
        }
        if (stage == 4) {
            zox_tst_check(parts_window_active_tab(world, current) == 1, "refreshing Parts lost the active Gear tab");
        } else {
            int lines = 0, overlays = 0;
            entity hand_icon = 0;
            iter children = zox_children(world, zox_get_link(world, body_grid, ListUILink));
            while (zox_children_next(children)) {
                for (int i = 0; i < children.count; i++) {
                    const entity child = children.entities[i];
                    lines += zox_has(child, Line2D);
                    const entity icon = zox_get_child_by_id(world, child, zox_id(Icon));
                    if (zox_valid(icon) && zox_get_link(world, icon, SlotLink) == detach_hand) {
                        hand_icon = icon;
                    }
                    const entity overlay = zox_valid(icon) ? zox_get_child_by_id(world, icon, zox_id(IconOverlay)) : 0;
                    overlays += zox_valid(overlay) && zox_getv(overlay, Alpha) > 0;
                }
            }
            zox_tst_check(parts_window_active_tab(world, current) == 0 && !overlays,
                "reopened Parts has the wrong tab or [%i] cooldown overlays", overlays);
            zox_tst_check(lines == 14, "reopened Parts has [%i] hierarchy lines for [15] slots", lines);
            zox_tst_check(zox_valid(hand_icon) && !zox_get_link(world, hand_icon, DataLink) &&
                zox_has(hand_icon, TooltipText) && !strncmp(zox_getv(hand_icon, TooltipText), "Empty ", 6),
                "reopened Parts did not show the empty hand slot");
            if (!reopened_captured) {
                reopened_captured = 1;
                zox_tst_ui_capture("parts_reopened.bmp");
                return 0;
            }
            if (zox_screenshot_request[0]) {
                return 0;
            }
            return 1;
        }
        const entity close = zox_tst_find_click(world, current, on_closed_taskbar_window);
        zox_tst_check(zox_valid(close), "the Parts window has no close button");
        if (!zox_valid(close)) {
            return 1;
        }
        zox_tst_click(world, dbg_player, close);
        old_window = current;
        stage++;
        return 0;
    }
    const entity body_button = zox_tst_parts_tab_button(world, window, 0);
    const entity gear_button = zox_tst_parts_tab_button(world, window, 1);
    if (!gear_button || !body_button || zox_get_children_count(world, window) < 2) {
        zox_tst_waiting = "the Gear and Body tabs and their pages";
        return 0;
    }
    gear_view = zox_getv(gear_button, Target);
    body_view = zox_getv(body_button, Target);
    if (stage == 2) {
        if (!zox_tst_parts_visible_icons(world, body_view) || zox_tst_parts_visible_icons(world, gear_view)) {
            return 0;
        }
        zox_tst_check(zox_has(window, MenuEquipment) && zox_has(window, MenuBody),
            "the taskbar's two menu identities are not retained");
        zox_tst_check(zox_get_link(world, window, ScrollviewLink) == body_view, "Body is not the first tab");
        zox_tst_check(zox_tst_parts_frame_count(world, body_view, zox_id(BodyFrame)) == 17, "Body did not show all 17 slots");
        zox_tst_check(zox_tst_parts_frame_count(world, gear_view, zox_id(EquipFrame)) == 2, "Gear did not retain both empty slots");
        int parts_entries = 0, equipment_entries = 0;
        iter registered = zox_children(world, taskbar_manager);
        while (zox_children_next(registered)) {
            for (int i = 0; i < registered.count; i++) {
                const TaskbarData* data = zox_get(registered.entities[i], TaskbarData);
                parts_entries += data->component_id == zox_id(MenuBody);
                equipment_entries += data->component_id == zox_id(MenuEquipment);
            }
        }
        zox_tst_check(parts_entries == 1 && equipment_entries == 0,
            "Parts has [%i] taskbar entries and Equipment has [%i]", parts_entries, equipment_entries);
        const entity canvas = zox_get_parent_by_id(world, window, zox_id(Canvas));
        const entity taskbar = zox_get_child_by_id(world, canvas, zox_id(Taskbar));
        const entity body = zox_get_child_by_id(world, taskbar, zox_id(WindowBody));
        const int width = zox_getv(body, LayoutSize).x;
        entity frames[32];
        const uint count = zox_get_children_by_id(world, body, frames, 32, zox_id(TaskbarWindowID));
        int clipped = 0;
        for (uint i = 0; i < count; i++) {
            clipped += 2 * abs(zox_getv(frames[i], LayoutPosition).x) + zox_getv(frames[i], LayoutSize).x > width;
        }
        zox_tst_check(count > 0 && !clipped && width <= zox_getv(canvas, LayoutSize).x,
            "the taskbar has [%i] clipped buttons on the fixture canvas", clipped);
        const entity horizontal = zox_get_child_by_id(world, body_view, zox_id(HorizontalScrollbar));
        zox_tst_check(zox_valid(horizontal) && !zox_has(horizontal, Invisible),
            "the overflowing Body page has no visible horizontal scrollbar");
        if (!background) {
            if (!zox_tst_parts_page_drawn(world, body_view)) {
                return 0;
            }
            if (!body_captured) {
                body_captured = 1;
                zox_tst_ui_capture("parts_body.bmp");
                return 0;
            }
            if (zox_screenshot_request[0]) {
                return 0;
            }
            if (!body_scrolled) {
                const entity content = zox_get_link(world, body_view, ListUILink);
                const entity handle = zox_get_child_by_id(world, horizontal, zox_id(ScrollbarHandle));
                const int end = zox_getv(handle, SlideBounds).y;
                zox_tst_check(end > 0, "the Body page has no horizontal range to scroll");
                zox_setv(content, ListScrollX, end);
                body_scrolled = 1;
                return 0;
            }
            if (!body_end_captured) {
                body_end_captured = 1;
                zox_tst_ui_capture("parts_body_end.bmp");
                return 0;
            }
            if (zox_screenshot_request[0]) {
                return 0;
            }
        }
        zox_tst_click(world, dbg_player, gear_button);
        stage++;
        return 0;
    }
    if (zox_tst_parts_visible_icons(world, body_view) || !zox_tst_parts_visible_icons(world, gear_view)) {
        return 0;
    }
    zox_tst_check(zox_get_link(world, window, ScrollviewLink) == gear_view, "clicking Gear did not select its page");
    const entity empty_hat = zox_tst_parts_icon(world, gear_view, 0);
    zox_tst_check(zox_valid(empty_hat) && zox_has(empty_hat, TooltipText) &&
        !strcmp(zox_getv(empty_hat, TooltipText), "Empty Hat slot"), "the empty Hat slot has no placement tooltip");
    if (stage == 3) {
        if (!background) {
            if (!zox_tst_parts_page_drawn(world, gear_view)) {
                return 0;
            }
            if (!gear_captured) {
                gear_captured = 1;
                zox_tst_ui_capture("parts_gear.bmp");
                return 0;
            }
            if (zox_screenshot_request[0]) {
                return 0;
            }
        }
        if (!zox_alive(detach_hand)) {
            zox_tst_check(0, "the fixture's hand slot was destroyed before removal");
            return 1;
        }
        if (zox_get_link(world, detach_hand, DataLink)) {
            zox_set_link(world, detach_hand, DataLink, 0);
            return 0;
        }
        zox_set_link(world, detach_slot, DataLink, 0);
        stage++;
        return 0;
    }
    return 1;
}

static void zox_tst_parts_tabs_check(ecs* world) {
    (void) world;
}

void zox_tsts_parts_tabs(ecs* world) {
    (void) world;
    zox_tst_add("parts_tabs", zox_tst_parts_tabs_ready, zox_tst_parts_tabs_check, 30);
    zox_tst_set_setup("parts_tabs", NULL, 1);
    zox_tst_set_app("parts_tabs");
}
