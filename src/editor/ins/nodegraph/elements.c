static void nodegraph_view_layer(ecs* world, entity list, entity element, byte above) {
    zox_setv(element, Layer, zox_getv(list, Layer) + above);
    zox_setv(element, BonusLayer, above - 1);
}

static entity spawn_nodegraph_role_button(ecs* world, entity list, const char* label, int2 at, int2 size,
    byte font, byte alignment, entity role, entity target)
{
    const entity2 button = spawn_styled_panel_button(world, list, label, at, size, alignment, font, role);
    nodegraph_view_layer(world, list, button.x, 4);
    zox_setv(button.y, Layer, zox_getv(list, Layer) + 5);
    zox_setv(button.x, Target, target);
    zox_setv(button.x, ClickEvent, &button_event_nodegraph_node);
    return button.x;
}

// a button in the view, layer over the list's (4: over its lines)
static entity spawn_nodegraph_view_button(ecs* world, entity list, const char* text, int2 position, int2 size,
    byte font, color outline, entity target, byte above)
{
    const byte layer = zox_getv(list, Layer) + above;
    const byte2 padding = { 4, 2 };
    const entity2 e2 = spawn_button(world, prefab_button, list, text, position, size, float2_half,
        zox_alignment_centre, font, padding, editor_button_fill, outline, editor_color_font, editor_color_fonto);
    zox_setv(e2.x, FrameCorner, editor_button_corner);
    nodegraph_view_layer(world, list, e2.x, above);
    zox_setv(e2.y, Layer, layer + 1);
    zox_setv(e2.x, Target, target);
    zox_setv(e2.x, ClickEvent, ((ClickEvent) { &button_event_nodegraph_node }).value);
    // its text fits it, and zooms with it (TextFit)
    zox_add(e2.y, TextFit);
    zox_setv(e2.y, TextFitFontSize, font);
    zox_setv(e2.y, TextFitWidth, size.x);
    return e2.x;
}

static entity nodegraph_spawn_value_field(ecs* world, entity list, entity target, const char* value,
    int2 position, int2 size, byte font)
{
    const byte layer = zox_getv(list, Layer) + 5;
    const entity2 field = spawn_styled_panel_field(world, list, value, position, size, font);
    zox_add(field.x, NodegraphValueField);
    zox_setv(field.x, Target, target);
    nodegraph_view_layer(world, list, field.x, 5);
    zox_setv(field.y, Layer, layer + 1);
    return field.x;
}

static void nodegraph_view_socket(ecs* world, entity list, int2 at, color tint) {
    const entity socket = spawn_panel_socket(world, list, at, tint, 0);
    nodegraph_view_layer(world, list, socket, 5);
}

static entity nodegraph_action_socket(ecs* world, entity list, int2 at, color tint, entity target, ClickEvent action) {
    const entity socket = spawn_panel_socket(world, list, at, tint, 1);
    zox_set_link(world, socket, NodegraphSocketLink, target);
    zox_setv(socket, ClickEvent, action.value);
    nodegraph_view_layer(world, list, socket, 5);
    return socket;
}

// a pin's button on a panel's edge (an input left, an output right): clicked, it wires (button_event_nodegraph_pin)
static void spawn_nodegraph_pin_button(ecs* world, entity list, const char* label, int2 at, int2 size, entity pin,
    byte chosen)
{
    const entity e = spawn_nodegraph_role_button(world, list, label, at, size, nodegraph_pin_font,
        zox_has(pin, NodeOutput) ? zox_alignment_right : zox_alignment_left,
        chosen ? zox_id(PanelHeader) : zox_id(PanelCaption), pin);
    zox_setv(e, ClickEvent, &button_event_nodegraph_pin);
    if (zox_has(pin, NodeInput)) {
        zox_add(e, ClickOnPress);
    }
}

static void nodegraph_exec_socket(ecs* world, entity list, int2 at, entity node, byte output, byte selected) {
    const color tint = selected ? nodegraph_chosen_color : nodegraph_socket_color;
    if (output && nodegraph_terminal(world, node)) {
        nodegraph_view_socket(world, list, at, tint);
        return;
    }
    const entity socket = nodegraph_action_socket(world, list, at, tint, node,
        (ClickEvent) { button_event_nodegraph_execution });
    if (output) {
        zox_add(socket, NodegraphExecOutput);
    }
}

static void nodegraph_spawn_pin_value(ecs* world, entity list, entity canvas, entity target, const char* text,
    int2 at, int2 size, byte font)
{
    byte count;
    const char* const* options = nodegraph_value_options(world, target, &count);
    if (options && zox_has(target, ByteValue)) {
        const byte layer = zox_getv(list, Layer) + 5;
        const entity control = spawn_dropdown_action(world, list, canvas, at, size, float2_half, options, count,
            zox_getv(target, ByteValue), font, layer, (ClickEvent) { button_event_nodegraph_enum });
        zox_setv(control, Target, target);
        nodegraph_view_layer(world, list, control, 5);
    } else {
        nodegraph_spawn_value_field(world, list, target, text, at, size, font);
    }
}

// where a node's next property row goes
typedef struct {
    ecs* world;
    entity list;
    entity node;
    int2 at;
    int width;
    int caption;
} NodegraphPropertyDraw;

static void nodegraph_draw_property(entity component, const char* label, const char* value, byte toggle, void* context) {
    NodegraphPropertyDraw* draw = context;
    ecs* world = draw->world;
    const int caption = draw->caption;
    const int left = draw->at.x - draw->width / 2;
    const int2 caption_at = { left, draw->at.y };
    const entity text = spawn_text(world, prefab_text, draw->list, caption_at, float2_half, nodegraph_pin_font,
        zox_alignment_left, byte2_single(2), label, style_font(world, zox_id(PanelCaption)), color_clear);
    link_element_style(world, text, zox_id(PanelCaption));
    nodegraph_view_layer(world, draw->list, text, 4);
    zox_add(text, TextFit);
    zox_setv(text, TextFitFontSize, nodegraph_pin_font);
    zox_setv(text, TextFitWidth, caption);
    const int2 size = { draw->width - caption - 4, nodegraph_view_pin.y };
    const int2 at = { left + caption + 4 + size.x / 2, draw->at.y };
    entity field;
    if (toggle) {
        const byte active = value[0] == '1';
        field = spawn_toggle(world, prefab_button, draw->list, active ? "On" : "Off", at, size, float2_half,
            nodegraph_pin_font, (byte2) { 4, 2 }, style_fill(world, zox_id(PanelInset)),
            style_outline(world, zox_id(PanelInset)), style_font(world, zox_id(PanelInset)),
            style_font_outline(world, zox_id(PanelInset)), active);
        zox_setv(field, FrameCorner, 2);
        link_element_style(world, field, zox_id(PanelInset));
        zox_setv(field, Target, draw->node);
        zox_setv(field, ClickEvent, &button_event_nodegraph_property_toggle);
        nodegraph_view_layer(world, draw->list, field, 5);
    } else {
        field = nodegraph_spawn_value_field(world, draw->list, draw->node, value, at, size, nodegraph_pin_font);
    }
    zox_set_link(world, field, NodegraphPropertyLink, component);
    draw->at.y -= nodegraph_pin_step;
}

