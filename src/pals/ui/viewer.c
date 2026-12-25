// The pal viewer: a slot a pal's put in to see it, its model turning, its name, level, what it can do and its health, and
//  arrows that swap it for the next in the window. It's in the slot as in any other, not in the window too; shut, it's back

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

// the next of those in the window, or the one before; none in it yet, the first
static void pals_step(ecs* world, entity clicked, int by) {
    const entity viewer = pals_window_of(world, clicked), owner = pals_window_owner(world, viewer);
    const entity slot = pal_view_slot(world, viewer), viewed = pal_viewed(world, viewer);
    if (!zox_valid(owner) || !zox_valid(slot)) {
        return;
    }
    entity_array_d* pals = pals_collect(world, owner);
    const int count = (int) pals->size;
    int at = by > 0 ? -1 : count;
    for (int i = 0; i < count; i++) {
        at = pals->data[i] == viewed ? i : at;
    }
    for (int n = 1; n <= count; n++) {
        const entity pal = pals->data[((at + n * by) % count + count) % count];
        if (pal != viewed && pal_shelved(world, pal)) {
            data_ui_set(world, slot, pal);
            break;
        }
    }
    dispose_entity_array_d(pals);
}

void pals_before_click(ecs* world, ClickEventData event) {
    pals_step(world, event.clicked, -1);
}

void pals_after_click(ecs* world, ClickEventData event) {
    pals_step(world, event.clicked, 1);
}

static void on_closed_pal_viewer(ecs* world, ClickEventData event) {
    ui_pop_out(world, pals_window_of(world, event.clicked));
}

static entity spawn_pals_text(ecs* world, entity parent, int2 at, byte font, const char* text) {
    const entity e = spawn_text(world, prefab_text, parent, at, float2_half, font, zox_alignment_top_left, byte2_zero, text,
        style_font(world, zox_id(Button)), style_font_outline(world, zox_id(Button)));
    zox_add(e, TextFit);
    zox_setv(e, TextFitFontSize, font);
    zox_setv(e, TextFitWidth, 0);
    return e;
}

entity spawn_player_menu_pal_viewer(ecs* world, entity player) {
    const entity canvas = zox_get_link(world, player, CanvasLink);
    if (!zox_valid(canvas)) {
        return 0;
    }
    const int s = ui_scale, margin = 6 * s, gap = 2 * s, view = 112 * s, face = 96 * s;
    const byte font = 5 * s;
    const int2 row = { view, (default_frame_size / 4) * s }, bar = { view, 11 * s }, arrow = int2_single(16 * s);
    const int2 size = { margin * 2 + view, margin * 2 + face + 46 * s + bar.y + row.y };
    // beside the pals window, on the screen
    const entity shelf = zox_get_child_by_id(world, canvas, zox_id(MenuPals));
    const int beside = zox_valid(shelf) ? (zox_getv(shelf, LayoutSize).x + size.x) / 2 + gap : 0;
    const int2 at = { int_max(0, int_min(beside, (zox_getv(canvas, LayoutSize).x - size.x) / 2)), 0 };
    const entity3 window = spawn_window(world, prefab_window, prefab_body, "Pal", canvas, at, size, float2_half,
        8 * s, (byte2) { 6 * s, 3 * s }, &on_closed_pal_viewer);
    const entity body = window.z, button = zox_id(Button);
    zox_add(window.x, MenuPalViewer);
    zox_add(window.x, PalsWindow);
    const int left = -view / 2, foot = -size.y / 2 + margin + row.y / 2;
    int y = size.y / 2 - margin;
    const entity portrait = spawn_styled_panel(world, body, (int2) { 0, y - face / 2 }, int2_single(face), zox_id(PanelInset), 4);
    zox_add(portrait, PalPortrait);
    y -= face + 3 * s;
    zox_add(spawn_pals_text(world, body, (int2) { left, y }, 6 * s, " "), PalNameText);
    y -= 9 * s;
    zox_add(spawn_pals_text(world, body, (int2) { left, y }, font, " "), PalFactsText);
    const entity2 health = spawn_ui_bar(world, prefab_bar2, body, (int2) { 0, foot + row.y / 2 + gap + bar.y / 2 }, bar,
        float2_half, font, (byte2) { 2, 2 }, back_bar_color, front_bar_color);
    zox_add(health.x, PalHealthBar);
    zox_add(health.y, PalHealthText);
    const entity slot = spawn_pal_place(world, body, (int2) { 0, foot }, int2_single(row.y), int2_single((default_icon_size / 4) * s), font, 0);
    zox_add(slot, PalViewSlot);
    zox_set_unique_name(slot, "pal_view_slot");
    const entity2 before = spawn_styled_panel_button(world, body, "<", (int2) { left + arrow.x / 2, foot }, arrow,
        zox_alignment_centre, font, button);
    zox_setv(before.x, ClickEvent, &pals_before_click);
    const entity2 after = spawn_styled_panel_button(world, body, ">", (int2) { -left - arrow.x / 2, foot }, arrow,
        zox_alignment_centre, font, button);
    zox_setv(after.x, ClickEvent, &pals_after_click);
    scale_to_fit_add(world, body, size);
    return window.x;
}
