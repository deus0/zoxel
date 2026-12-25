// The pal viewer: a slot a pal's put in to see it, its model turning, its name, level, what it can do and its health.
//  It's in the slot as in any other, not in the window too; shut, it's back in its own. The slot's under the picture, on the
//  right, beside what's said of it

static entity pal_view_slot(ecs* world, entity viewer) {
    entity_array_d* parts = create_entity_array_d(initial_dynamic_array_size);
    pals_tree_collect(world, viewer, parts);
    entity slot = 0;
    for (size_t i = 0; i < parts->size && !slot; i++) {
        slot = zox_has(parts->data[i], PalViewSlot) ? parts->data[i] : 0;
    }
    dispose_entity_array_d(parts);
    return slot;
}

// the pal shown, 0 none
static entity pal_viewed(ecs* world, entity viewer) {
    const entity slot = pal_view_slot(world, viewer);
    const entity pal = zox_valid(slot) ? zox_get_link(world, slot, DataLink) : 0;
    return zox_valid(pal) && zox_has(pal, PalOrder) ? pal : 0;
}

static void on_closed_pal_viewer(ecs* world, ClickEventData event) {
    ui_pop_out(world, pals_window_of(world, event.clicked));
}

entity spawn_player_menu_pal_viewer(ecs* world, entity player) {
    const entity canvas = zox_get_link(world, player, CanvasLink);
    if (!zox_valid(canvas)) {
        return 0;
    }
    const float s = ui_scale;
    const int margin = 6 * s, gap = 2 * s, view = 112 * s, face = 96 * s;
    const byte font = 5 * s;
    const int slot_size = (default_frame_size / 4) * s, info = 41 * s;     // what's said of it, beside its slot
    const int2 bar = { view, 11 * s };
    const int2 size = { margin * 2 + view, margin * 2 + face + 3 * s + info + gap + bar.y };
    // beside the pals window, on the screen
    const entity shelf = zox_get_child_by_id(world, canvas, zox_id(MenuPals));
    const int beside = zox_valid(shelf) ? (zox_getv(shelf, LayoutSize).x + size.x) / 2 + gap : 0;
    const int2 at = { int_max(0, int_min(beside, (zox_getv(canvas, LayoutSize).x - size.x) / 2)), 0 };
    const entity3 window = spawn_window_styled(world, zox_id(MenuPals), zox_id(MenuPals), prefab_window, prefab_body, "Pal",
        canvas, at, size, float2_half, 8 * s, (byte2) { 6 * s, 3 * s }, &on_closed_pal_viewer, 0, NULL);
    const entity body = window.z;
    zox_add(window.x, MenuPalViewer);
    zox_add(window.x, PalsWindow);
    const int left = -view / 2, foot = -size.y / 2 + margin + bar.y / 2;
    int y = size.y / 2 - margin;
    const entity portrait = spawn_styled_panel(world, body, (int2) { 0, y - face / 2 }, int2_single(face), zox_id(PanelInset), 4);
    zox_add(portrait, PalPortrait);
    y -= face + 3 * s;
    const int2 beside_info = { (view - slot_size) / 2, y - info / 2 };
    zox_add(spawn_pals_text(world, body, (int2) { left, y }, 6 * s, " "), PalNameText);
    y -= 9 * s;
    zox_add(spawn_pals_text(world, body, (int2) { left, y }, font, " "), PalFactsText);
    const entity2 health = spawn_ui_bar(world, prefab_bar2, body, (int2) { 0, foot }, bar,
        float2_half, font, (byte2) { 2, 2 }, back_bar_color, front_bar_color);
    zox_add(health.x, PalHealthBar);
    zox_add(health.y, PalHealthText);
    const entity slot = spawn_pal_place(world, body, beside_info, int2_single(slot_size), int2_single((default_icon_size / 4) * s), font, 0);
    zox_add(slot, PalViewSlot);
    zox_set_unique_name(slot, "pal_view_slot");
    scale_to_fit_add(world, body, size);
    return window.x;
}
