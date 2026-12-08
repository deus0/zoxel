// tst: parts_tabs, Gear and Body are grids on one parts window, switched by their tab buttons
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
                visible += zox_has(icons[j], DataUI) && !zox_getv(icons[j], Invisible);
            }
        }
    }
    return visible;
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
    static entity window, gear_view, body_view, detach_slot;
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
            set_TooltipText(world, gear, slot_names[i ? zox_slot_shirt : zox_slot_hat]);
            zox_set_parent_non_fragment(world, gear, root);
        }
        entity body_slots[15];
        for (byte i = 0; i < 15; i++) {
            const entity body = zox_new();
            body_slots[i] = body;
            zox_add(body, Slot);
            zox_add(body, BodySlot);
            zox_setv(body, SlotType, i);
            set_TooltipText(world, body, slot_names[i]);
            zox_set_parent_non_fragment(world, body, i < 13 ? root : body_slots[i - 1]);
        }
        const entity arm = zox_new();
        zox_add(arm, BodyPart);
        detach_slot = body_slots[12];
        zox_set_link(world, detach_slot, DataLink, arm);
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
        const entity refreshed = zox_get_link(world, dbg_player, PartsWindowLink);
        if (!zox_valid(refreshed)) {
            zox_tst_waiting = "the open Parts window to refresh after an arm removal";
            return 0;
        }
        const entity body_button = zox_tst_parts_tab_button(world, refreshed, 0);
        const entity body_grid = zox_valid(body_button) ? zox_getv(body_button, Target) : 0;
        const int remaining = zox_tst_parts_frame_count(world, body_grid, zox_id(BodyFrame));
        if (!remaining) {
            return 0;
        }
        zox_tst_check(remaining == 13, "the open Parts window has [%i] body slots after the arm removal, expected 13", remaining);
        zox_tst_check(parts_window_active_tab(world, refreshed) == 1, "refreshing Parts lost the active Gear tab");
        return 1;
    }
    const entity body_button = zox_tst_parts_tab_button(world, window, 0);
    const entity gear_button = zox_tst_parts_tab_button(world, window, 1);
    if (!gear_button || !body_button || zox_get_children_count(world, window) < 2) {
        zox_tst_waiting = "the Gear and Body tabs and their grids";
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
        zox_tst_check(zox_tst_parts_frame_count(world, body_view, zox_id(BodyFrame)) == 15, "Body did not show all 15 slots");
        zox_tst_check(zox_tst_parts_frame_count(world, gear_view, zox_id(EquipFrame)) == 2, "Gear did not retain both empty slots");
        zox_tst_click(world, dbg_player, gear_button);
        stage++;
        return 0;
    }
    if (zox_tst_parts_visible_icons(world, body_view) || !zox_tst_parts_visible_icons(world, gear_view)) {
        return 0;
    }
    zox_tst_check(zox_get_link(world, window, ScrollviewLink) == gear_view, "clicking Gear did not select its grid");
    const entity empty_hat = zox_tst_parts_icon(world, gear_view, 0);
    zox_tst_check(zox_valid(empty_hat) && zox_has(empty_hat, TooltipText) &&
        !strcmp(zox_getv(empty_hat, TooltipText), "Empty Hat slot"), "the empty Hat slot has no placement tooltip");
    if (stage == 3) {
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
