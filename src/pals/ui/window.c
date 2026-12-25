// The pals window: their box's slots (fun/box.c) in a grid, as an inventory's: put where they're wanted, swapped, its columns
//  fit its width and it scrolls; overlaid as they're out or resting (overlay.c). On its footer how many there are and are
//  out, and a button that opens the viewer (viewer.c), lit while it's open
#define pals_rows_shown 6

static entity pals_window_of(ecs* world, entity e) {
    return zox_get_parent_by_id(world, e, zox_id(Window));
}

// everything of the window's, its parts' parts too
void pals_tree_collect(ecs* world, entity e, entity_array_d* parts) {
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            if (!zox_has(it.entities[i], Glyph)) {
                entity_array_d_add(parts, it.entities[i]);
                pals_tree_collect(world, it.entities[i], parts);
            }
        }
    }
}

// whose window it is
static entity pals_window_owner(ecs* world, entity window) {
    const entity canvas = zox_valid(window) ? zox_get_parent(world, window) : 0;
    return zox_valid(canvas) ? zox_get_link(world, canvas, PlayerLink) : 0;
}

// a slot of the box clicked: as any slot's, but only pals go in
void pal_box_click(ecs* world, ClickEventData event) {
    const entity mouse = get_player_data_mouse(world, event.clicker);
    const entity carried = zox_valid(mouse) ? zox_get_link(world, mouse, DataLink) : 0;
    if (zox_valid(mouse) && (!zox_valid(carried) || zox_has(carried, PalOrder))) {
        data_ui_click_transfer(world, mouse, event.clicked);
    }
}

// the viewer's slot clicked: its pal leaves for the mouse; one on the mouse already is put there; what's no pal isn't for it
void pals_icon_click(ecs* world, ClickEventData event) {
    const entity owner = pals_window_owner(world, pals_window_of(world, event.clicked));
    const entity pal = zox_get_link(world, event.clicked, DataLink), mouse = get_player_data_mouse(world, event.clicker);
    const entity carried = zox_valid(mouse) ? zox_get_link(world, mouse, DataLink) : 0;
    if (!zox_valid(owner) || (zox_valid(carried) && !zox_has(carried, PalOrder))) {
        return;
    }
    if (zox_valid(mouse)) {
        if (zox_valid(pal)) {
            data_ui_hold_from(world, mouse, event.clicked);
        }
        data_ui_set(world, event.clicked, zox_valid(carried) ? carried : 0);
        data_ui_set(world, mouse, zox_valid(pal) ? pal : 0);
    }
}

// the viewer's place for a pal, taken and put by a click
static entity spawn_pal_place(ecs* world, entity parent, int2 at, int2 frame, int2 size, byte font, uint index) {
    const entity3 spawned = spawn_frame(world, prefab_frame, prefab_icon, 0, parent, at, frame, size, font, (byte) index);
    const entity icon = spawned.y;
    zox_add(icon, DataUI);
    zox_add(icon, NavigationElement);
    zox_add(icon, ClickOnPress);
    zox_add(icon, SilentHold);
    zox_add(icon, PickupDisabled);
    zox_add(icon, DataDirty);
    zox_setv(icon, ClickEvent, &pals_icon_click);
    return icon;
}

void pals_viewer_click(ecs* world, ClickEventData event) {
    const entity owner = pals_window_owner(world, pals_window_of(world, event.clicked));
    if (zox_valid(owner)) {
        toggle_ui_with_id(world, &spawn_player_menu_pal_viewer, zox_id(MenuPalViewer), owner);
    }
}

entity spawn_player_menu_pals(ecs* world, entity player) {
    const entity canvas = zox_get_link(world, player, CanvasLink);
    if (!zox_valid(canvas)) {
        return 0;
    }
    const entity box = pal_box(world, player);
    if (!box) {
        return 0;       // none till their game's loaded (sys/journal.c)
    }
    const float s = ui_scale;     // under 1 in a window less than 272 high
    const int margin = 6 * s, gap = 2 * s, row = 16 * s;
    const byte font = 5 * s;
    entity slots[layouts2_children_capacity];
    const uint count = zox_get_children_by_id(world, box, slots, layouts2_children_capacity, zox_id(Slot));
    const int frame = (default_frame_size / 4) * s, icon_size = (default_icon_size / 4) * s;
    const byte2 padding = { 2 * s, 0 }, margins = byte2_single(4 * s);     // a slots' grid's (huds/ins/datagrid3.c), no gap between its rows
    const uint rows = (count + pal_box_row - 1) / pal_box_row;
    const byte2 cells = { pal_box_row, int_min(255, rows) }, shown = { pal_box_row, int_min(rows, pals_rows_shown) };
    int2 size = calculate_grid_size(shown, frame, padding, margins);      // whole rows, nothing left under them
    size.x += rows > pals_rows_shown ? window_grid_bar_width : 0;
    const int foot = row + gap * 2;
    entity footer = 0;
    const entity3 window = spawn_window_styled(world, zox_id(MenuPals), zox_id(MenuPals), prefab_window, prefab_body, "Pals",
        canvas, int2_zero, size, float2_half, 8 * s, (byte2) { 6 * s, 3 * s }, &on_closed_taskbar_window, foot, &footer);
    zox_add(window.x, MenuPals);
    zox_add(window.x, PalsWindow);
    const entity2 page = spawn_grid_page(world, window.z, size);
    zox_set_link(world, window.x, ScrollviewLink, page.x);      // its columns fit its width (windows/sys/layout.c)
    spawn_datagrid_slots2_cells(world, page.y, cells, prefab_frame, prefab_icon, frame, icon_size, font, int2_zero, 0, 0,
        slots, count, 0, 1, (ClickEvent) { pal_box_click }, NULL);
    zox_add(page.y, ListPositionDirty);
    zox_add(page.y, ListPositionUpdate);
    // its footer: how many, and the viewer's button, each at its side as the window's resized
    const entity said = spawn_text(world, prefab_text, footer, (int2) { margin, 0 }, (float2) { 0, 0.5f }, font, zox_alignment_left,
        byte2_zero, "Pals", style_font(world, zox_id(Button)), style_font_outline(world, zox_id(Button)));
    zox_add(said, PalsCountText);
    const entity3 look = spawn_frame(world, prefab_frame_selectable, prefab_icon, 0, footer, (int2) { -margin - row / 2, 0 }, int2_single(row),
        int2_single(11 * s), font, 0);
    zox_setv(look.x, Anchor, ((float2) { 1, 0.5f }));
    zox_add(look.x, LitFrame);
    zox_add(look.x, PalViewerFrame);
    link_element_style(world, look.x, zox_id(PalFrame));
    const entity view = look.y;
    zox_set_unique_name(view, "pals_viewer_button");
    zox_add(view, NavigationElement);
    zox_add(view, PalViewerButton);
    zox_setv(view, ClickEvent, &pals_viewer_click);
    zox_setv(view, TooltipEvent, &tooltip_text_event);
    set_TooltipText(world, view, "View Pal");
    clone_texture_file_to_entity(world, view, "pal_view");
    return window.x;
}
