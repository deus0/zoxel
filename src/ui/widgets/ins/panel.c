// Workspace surfaces and controls using the regular texture frame and text prefabs.
entity spawn_styled_panel(ecs* world, entity parent, int2 at, int2 size, entity role, byte corner) {
    const entity panel = spawn_uic(world, prefab_element_frame, parent, float2_half, at, size, size,
        style_fill(world, role), style_outline(world, role));
    zox_setv(panel, FrameCorner, corner);
    zox_setv(panel, OutlineThickness, 2);
    link_element_style(world, panel, role);
    return panel;
}

entity2 spawn_styled_panel_button(ecs* world, entity parent, const char* label, int2 at, int2 size,
    byte alignment, byte font, entity role)
{
    const entity2 button = spawn_button(world, prefab_button, parent, label, at, size, float2_half,
        alignment, font, (byte2) { 8, 2 }, style_fill(world, role), style_outline(world, role),
        style_font(world, role), style_font_outline(world, role));
    zox_setv(button.x, FrameCorner, 4);
    zox_setv(button.x, OutlineThickness, 2);
    if (alignment == zox_alignment_left) {
        zox_setv(button.y, Anchor, ((float2) { 0, 0.5f }));
    } else if (alignment == zox_alignment_right) {
        zox_setv(button.y, Anchor, ((float2) { 1, 0.5f }));
    }
    link_element_style(world, button.x, role);
    zox_add(button.y, TextFit);
    zox_setv(button.y, TextFitFontSize, font);
    zox_setv(button.y, TextFitWidth, size.x);
    return button;
}

entity2 spawn_styled_panel_field(ecs* world, entity parent, const char* value, int2 at, int2 size, byte font) {
    const entity2 field = spawn_styled_panel_button(world, parent, value, at, size, zox_alignment_left,
        font, zox_id(PanelInset));
    zox_setv(field.x, FrameCorner, 2);
    zox_add(field.x, TextLabel);
    zox_add(field.x, TextInput);
    zox_add(field.x, TextInputSubmit);
    zox_setv(field.x, ClickEvent, &on_click_input_field);
    return field;
}

entity spawn_pan_grid(ecs* world, entity list) {
    const entity grid = spawn_ui(world, prefab_element, list, float2_half, int2_zero, int2_single(1), int2_single(1));
    zox_setv(grid, PanGridPeriod, 0);
    zox_setv(grid, Layer, zox_getv(list, Layer) + 1);
    return grid;
}

entity spawn_panel_socket(ecs* world, entity parent, int2 at, color tint, byte interactive) {
    const int2 size = { 12, 12 };
    const entity socket = spawn_uic(world, interactive ? prefab_clickable : prefab_element_frame,
        parent, float2_half, at, size, size, tint, tint);
    zox_setv(socket, FrameCorner, 4);
    zox_setv(socket, OutlineThickness, 1);
    return socket;
}

static void panel_wire_segment(ecs* world, entity parent, int2 from, int2 to, color tint, byte layer) {
    if (!int2_equals(from, to)) {
        const entity line = spawn_ui_line2(world, parent, from, to, float2_half, float2_half, tint, 2, 0,
            float2_zero, int2_zero, layer);
        const byte base = zox_getv(parent, Layer);
        zox_setv(line, BonusLayer, layer > base ? layer - base - 1 : 0);
    }
}

// Soften right-angle bends while preserving the anchors and route corridors.
void spawn_panel_wire(ecs* world, entity parent, const int2* points, int count, color tint, byte layer) {
    int2 at = points[0];
    for (int i = 1; i < count; i++) {
        const int2 corner = points[i];
        if (int2_equals(at, corner)) {
            continue;
        }
        const int2 incoming = int2_subtract(corner, at);
        int next = i + 1;
        while (next < count && int2_equals(points[next], corner)) {
            next++;
        }
        const int2 outgoing = next < count ? int2_subtract(points[next], corner) : int2_zero;
        const int first = abs(incoming.x) + abs(incoming.y), second = abs(outgoing.x) + abs(outgoing.y);
        const int radius = int_min(9, int_min(first, second) / 2);
        if (radius >= 3 && ((incoming.x && outgoing.y) || (incoming.y && outgoing.x))) {
            const int2 a = { corner.x - incoming.x * radius / first, corner.y - incoming.y * radius / first };
            const int2 b = { corner.x + outgoing.x * radius / second, corner.y + outgoing.y * radius / second };
            const int2 middle = { (a.x + b.x + 2 * corner.x) / 4, (a.y + b.y + 2 * corner.y) / 4 };
            panel_wire_segment(world, parent, at, a, tint, layer);
            panel_wire_segment(world, parent, a, middle, tint, layer);
            panel_wire_segment(world, parent, middle, b, tint, layer);
            at = b;
        } else {
            panel_wire_segment(world, parent, at, corner, tint, layer);
            at = corner;
        }
    }
}
