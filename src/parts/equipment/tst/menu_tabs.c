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

static byte zox_tst_parts_tabs_ready(ecs* world) {
    static int stage;
    static entity window, gear_view, body_view;
    zox_tst_progress(stage);
    if (stage == 0) {
        const entity canvas = zox_tst_ui_fixture_canvas(world);
        if (!canvas) {
            zox_tst_waiting = "the parts fixture canvas";
            return 0;
        }
        const entity character = zox_new();
        const entity root = zox_new();
        zox_add(root, Body);
        zox_set_unique_name(root, "Body");
        zox_set_parent_non_fragment(world, root, character);
        const entity gear = zox_new();
        zox_add(gear, Slot);
        zox_add(gear, EquipSlot);
        zox_set_parent_non_fragment(world, gear, root);
        const entity body = zox_new();
        zox_add(body, Slot);
        zox_add(body, BodySlot);
        zox_set_parent_non_fragment(world, body, root);
        zox_link(world, dbg_player, CharacterLink, character);
        zox_link(world, dbg_player, CanvasLink, canvas);
        stage++;
        return 0;
    }
    if (stage == 1 && !window) {
        window = spawn_player_menu_equipment(world, dbg_player);
        if (!window) {
            zox_tst_check(0, "the parts window did not spawn");
            return 1;
        }
        stage++;
        return 0;
    }
    const entity gear_button = zox_tst_parts_tab_button(world, window, 0);
    const entity body_button = zox_tst_parts_tab_button(world, window, 1);
    if (!gear_button || !body_button || zox_get_children_count(world, window) < 2) {
        zox_tst_waiting = "the Gear and Body tabs and their grids";
        return 0;
    }
    gear_view = zox_getv(gear_button, Target);
    body_view = zox_getv(body_button, Target);
    if (stage == 2) {
        if (!zox_tst_parts_visible_icons(world, gear_view) || zox_tst_parts_visible_icons(world, body_view)) {
            return 0;
        }
        zox_tst_check(zox_has(window, MenuEquipment) && zox_has(window, MenuBody),
            "the taskbar's two menu identities are not retained");
        zox_tst_check(zox_get_link(world, window, ScrollviewLink) == gear_view, "Gear is not the equipment entry's first tab");
        zox_tst_click(world, dbg_player, body_button);
        stage++;
        return 0;
    }
    if (zox_tst_parts_visible_icons(world, gear_view) || !zox_tst_parts_visible_icons(world, body_view)) {
        return 0;
    }
    zox_tst_check(zox_get_link(world, window, ScrollviewLink) == body_view, "clicking Body did not select its grid");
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
