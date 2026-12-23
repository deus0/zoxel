static void dock_tab_click(ecs* world, ClickEventData event) {
    const entity canvas = zox_get_parent_by_id(world, event.clicked, zox_id(Canvas));
    dock_tab_select(world, canvas, zox_get_link(world, event.clicked, DockTabLink));
}

static void dock_tab_close_click(ecs* world, ClickEventData event) {
    const entity content = zox_get_link(world, zox_get_parent(world, event.clicked), DockTabLink);
    if (zox_valid(content)) {
        zox_delete(content);
    }
}

// a tab's button, picked as it opens; the scene's has no content and no x
static void spawn_dock_tab_button(ecs* world, entity strip, const char* title, entity content) {
    const entity role = zox_id(PanelCaption);
    const int2 size = { dock_tab_width(strlen(title), content != 0), dock_tabs_height - 4 };
    const entity2 button = spawn_styled_panel_button(world, strip, title, int2_zero, size, zox_alignment_left,
        dock_tabs_font, role);
    zox_setv(button.x, Anchor, dock_left);
    zox_setv(button.x, Layer, dock_tab_layer + 1);
    zox_setv(button.y, Layer, dock_tab_layer + 2);
    zox_add(button.x, DockTabButton);
    zox_setv(button.x, ClickEvent, &dock_tab_click);
    zox_setv(button.x, ActiveColor, style_font(world, role));
    zox_setv(button.x, ActiveState, content != 0);
    if (!content) {
        return;
    }
    zox_link(world, button.x, DockTabLink, content);
    zox_add(button.x, ActiveStateDirty);
    const int side = dock_tab_close - 4;
    const entity2 close = spawn_styled_panel_button(world, button.x, "x", (int2) { -dock_tab_close / 2 - 1, 0 },
        int2_single(side), zox_alignment_centre, dock_tabs_font, role);
    zox_setv(close.x, Anchor, dock_right);
    zox_setv(close.x, Layer, dock_tab_layer + 3);
    zox_setv(close.y, Layer, dock_tab_layer + 4);
    zox_setv(close.y, TextFitWidth, 2 * side);  // its padding is wider than it
    zox_setv(close.x, ClickEvent, &dock_tab_close_click);
}

// content (a child of the canvas, selectable: no click goes through it) opened as a tab and picked
void dock_tab_open(ecs* world, entity canvas, entity content, const char* title) {
    entity strip = dock_tabs_strip(world, canvas);
    if (!strip) {
        const entity role = zox_id(WorkspaceSurface);
        const int2 size = { 1, dock_tabs_height };
        strip = spawn_uic(world, prefab_element_frame, canvas, float2_half, int2_zero, size, size,
            style_fill(world, role), style_outline(world, role));
        zox_set_unique_name(strip, "dock_tabs");
        zox_setv(strip, FrameCorner, 0);
        zox_setv(strip, Layer, dock_tab_layer);
        zox_add(strip, DockTabs);
        zox_add(strip, ActiveSingle);
        zox_add_ordered_children(strip);
        spawn_dock_tab_button(world, strip, "Scene", 0);
    }
    dock_tab_show(world, canvas, content);
    zox_add(content, DockTab);
    zox_add(content, Selectable);
    zox_setv(content, SelectState, 0);
    zox_setv(content, Anchor, float2_half);
    zox_setv(content, Layer, dock_tab_layer);
    spawn_dock_tab_button(world, strip, title, content);
    zox_add(canvas, Dirty);
}
