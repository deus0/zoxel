// The pals window: those not in the action bar or the viewer, an icon each in a grid that scrolls, overlaid as it's out or
//  resting (overlay.c); on its footer how many there are and are out, and a button that opens the viewer (viewer.c)
#define pals_columns 4
#define pals_spare_cells 8      // more than it has as it's opened, for those caught meanwhile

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

// in the window, not in the action bar, the viewer or on the mouse: it's in one place
byte pal_shelved(ecs* world, entity pal) {
    entity_array_d* holders = zox_linked_collect(world, DataLink, pal);
    byte shelved = 1;
    for (size_t i = 0; i < holders->size && shelved; i++) {
        shelved = !zox_has(holders->data[i], Slot) && !zox_has(holders->data[i], DataMouse) && !zox_has(holders->data[i], PalViewSlot);
    }
    dispose_entity_array_d(holders);
    return shelved;
}

// an icon clicked, the window's or the viewer's: its pal leaves for the mouse, to put in the action bar or the viewer; one
//  on the mouse already is put there; what's no pal isn't for here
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

// an empty place for a pal, taken and put by a click
static entity spawn_pal_place(ecs* world, entity parent, int2 at, int2 frame, int2 size, byte font, uint index) {
    const entity3 spawned = spawn_frame(world, prefab_frame, prefab_icon, 0, parent, at, frame, size, font, (byte) index);
    const entity icon = spawned.y;
    zox_setv(spawned.x, ChildIndex, index);     // its place in a grid (grid_system)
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
    const int s = ui_scale, margin = 6 * s, gap = 2 * s, row = 16 * s;
    const byte font = 5 * s;
    entity_array_d* pals = pals_collect(world, player);
    const uint count = pals->size + pals_spare_cells;
    dispose_entity_array_d(pals);
    const int2 frame = int2_single((default_frame_size / 4) * s), icon_size = int2_single((default_icon_size / 4) * s);
    const byte2 padding = byte2_single(2 * s), margins = byte2_single(2 * s);
    const int shown = 140 * s, foot = row + gap * 2;     // the grid's height, the footer's
    const byte fit = shown / (frame.y + padding.y);
    const uint needed = (count + pals_columns - 1) / pals_columns;
    const byte2 cells = { pals_columns, needed > 255 ? 255 : needed < fit ? fit : (byte) needed };
    const int2 grid_size = { calculate_grid_size(cells, frame.x, padding, margins).x + window_grid_bar_width * s, shown };
    const int2 size = { margin * 2 + grid_size.x, margin * 2 + shown };
    entity footer = 0;
    const entity3 window = spawn_window_styled(world, zox_id(MenuPals), zox_id(MenuPals), prefab_window, prefab_body, "Pals",
        canvas, int2_zero, size, float2_half, 8 * s, (byte2) { 6 * s, 3 * s }, &on_closed_taskbar_window, foot, &footer);
    const entity body = window.z;
    zox_add(window.x, MenuPals);
    zox_add(window.x, PalsWindow);
    const entity area = spawn_uic(world, prefab_element_frame, body, float2_half,
        int2_zero, grid_size, grid_size, (color) { 0, 0, 0, 0 }, (color) { 0, 0, 0, 0 });
    zox_set_unique_name(area, "pals_grid");
    const entity2 page = spawn_grid_page(world, area, grid_size);
    zox_setv(page.y, GridSize, cells);
    zox_setv(page.y, GridPadding, padding);
    zox_setv(page.y, GridMargins, margins);
    for (uint i = 0; i < (uint) cells.x * cells.y; i++) {
        const entity icon = spawn_pal_place(world, page.y, int2_zero, frame, icon_size, font, i);
        zox_setv(icon, PalCell, i);
    }
    zox_add(page.y, ListPositionDirty);
    zox_add(page.y, ListPositionUpdate);
    // its footer: how many, and the viewer's button, each at its side as the window's resized
    const entity said = spawn_text(world, prefab_text, footer, (int2) { margin, 0 }, (float2) { 0, 0.5f }, font, zox_alignment_left,
        byte2_zero, "Pals", style_font(world, zox_id(Button)), style_font_outline(world, zox_id(Button)));
    zox_add(said, PalsCountText);
    const entity3 look = spawn_frame(world, prefab_frame, prefab_icon, 0, footer, (int2) { -margin - row / 2, 0 }, int2_single(row),
        int2_single(11 * s), font, 0);
    zox_setv(look.x, Anchor, ((float2) { 1, 0.5f }));
    const entity view = look.y;
    zox_set_unique_name(view, "pals_viewer_button");
    zox_add(view, NavigationElement);
    zox_add(view, PalViewerButton);
    zox_setv(view, ClickEvent, &pals_viewer_click);
    zox_setv(view, TooltipEvent, &tooltip_text_event);
    set_TooltipText(world, view, "View Pal");
    clone_texture_file_to_entity(world, view, "pal_view");
    scale_to_fit_add(world, body, size);
    return window.x;
}
