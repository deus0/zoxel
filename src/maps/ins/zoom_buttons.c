// the big map's + and - on its header, left of its close button: a step of the wheel's zoom about the view's middle
static void map_zoom_by(ecs* world, entity button, int steps) {
    const entity window = zox_get_parent(world, zox_get_parent(world, button));
    const entity body = zox_get_child_by_id(world, window, zox_id(WindowBody));
    const entity view = zox_valid(body) ? zox_get_child_by_id(world, body, zox_id(MapView)) : 0;
    if (zox_valid(view) && zox_has(view, ListPannable)) {
        pan_view_zoom(world, view, steps, int2_zero);
    }
}

static void map_zoom_in_click(ecs* world, ClickEventData event) {
    map_zoom_by(world, event.clicked, 1);
}

static void map_zoom_out_click(ecs* world, ClickEventData event) {
    map_zoom_by(world, event.clicked, -1);
}

void spawn_map_zoom_buttons(ecs* world, entity header) {
    const entity kind = zox_id(Header);
    const int size = zox_getv(header, LayoutSize).y;
    for (int i = 0; i < 2; i++) {
        const entity e = spawn_button(world, prefab_clickable, header, i ? "+" : "-", (int2) { -size * (2 * (2 - i) + 1) / 2, 0 },
            int2_single(size - ui_scale), (float2) { 1, 0.5f }, zox_alignment_centre, 4 * ui_scale, byte2_single(0),
            style_fill(world, kind), style_outline(world, kind), style_font(world, kind), style_font_outline(world, kind)).x;
        zox_add(e, MapZoomButton);
        zox_setv(e, ClickEvent, i ? map_zoom_in_click : map_zoom_out_click);
    }
}
