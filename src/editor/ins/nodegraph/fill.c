// Draws a window's graph into its pan view: a part each
typedef struct {
    ecs* world;
    entity list, canvas, root;
    entity source, preview, selected;   // the window's
    byte layer, steps_shown;
    size_t linked;                      // nodes reached from the starts: the first of nodes
    NodegraphViewNode_array_d* nodes;
    entity_array_d* variables;
    NodegraphViewPlace_array_d* pins;   // each pin's and variable's socket, for the wires
    NodegraphViewLayout layout;
} NodegraphFill;

static byte nodegraph_snapshot_visible(const TextureData* pixels) {
    for (size_t i = 0; pixels && i < pixels->length; i++) {
        if (pixels->value[i].a) {
            return 1;
        }
    }
    return 0;
}

static byte nodegraph_view_find(const NodegraphViewPlace_array_d* places, entity e, int2* at) {
    for (size_t i = 0; i < places->size; i++) {
        if (places->data[i].e == e) {
            *at = places->data[i].position;
            return 1;
        }
    }
    return 0;
}

// a node's pins, inputs left and outputs right in rows under its execution sockets; returns the rows
static int nodegraph_fill_pins(NodegraphFill* fill, NodegraphViewNode node, int2 center) {
    ecs* world = fill->world;
    char label[256];
    int rows = 0;
    for (int side = 0; side < 2; side++) {
        entity_array_d* children = zox_children_collect(world, node.node, side ? zox_id(NodeOutput) : zox_id(NodeInput));
        rows = int_max(rows, children->size);
        const int2 size = { node.pin_width[side], fill->layout.pin.y };
        for (size_t p = 0; p < children->size; p++) {
            const entity pin = children->data[p];
            const NodegraphPinInfo info = nodegraph_pin_info(world, pin);
            const int2 at = { center.x + (side ? 1 : -1) * ((node.width - size.x) / 2 - 8),
                center.y - nodegraph_pin_step * ((int) p + 1) };
            if (info.editable) {
                nodegraph_pin_caption(world, pin, info, label, sizeof(label));
                const int caption = nodegraph_label_width(label, nodegraph_pin_font);
                const int left = at.x - size.x / 2;
                const int field = size.x - caption - 4;
                spawn_nodegraph_pin_button(world, fill->list, label, (int2) { left + caption / 2, at.y },
                    (int2) { caption, size.y }, pin, 0);
                nodegraph_variable_value(world, pin, label, sizeof(label));
                nodegraph_spawn_pin_value(world, fill->list, fill->canvas, pin, label,
                    (int2) { left + caption + 4 + field / 2, at.y }, (int2) { field, size.y }, nodegraph_pin_font);
            } else {
                nodegraph_pin_label(world, pin, info, label, sizeof(label));
                spawn_nodegraph_pin_button(world, fill->list, label, at, size, pin, pin == fill->source);
            }
            const int2 socket = nodegraph_pin_socket(node, center, side, p);
            nodegraph_action_socket(world, fill->list, socket, pin == fill->source ? color_white : info.tint, pin,
                (ClickEvent) { button_event_nodegraph_pin });
            NodegraphViewPlace_array_d_add(fill->pins, ((NodegraphViewPlace) { pin, socket }));
        }
        dispose_entity_array_d(children);
    }
    return rows;
}

// a panel's image in its sunk well
static entity nodegraph_fill_image(NodegraphFill* fill, int2 at, int width, int size, byte above, entity texture) {
    ecs* world = fill->world;
    const entity well = spawn_styled_panel(world, fill->list, at, (int2) { width, size + 8 }, zox_id(PanelInset), 5);
    nodegraph_view_layer(world, fill->list, well, 3);
    const entity image = spawn_image(world, prefab_element, fill->list, fill->canvas, at, int2_single(size), float2_half,
        zox_getv(fill->list, Layer) + above, 0, texture);
    nodegraph_view_layer(world, fill->list, image, above);
    return image;
}

// a node's card: its title, execution sockets, pins, properties and its step's icon
static void nodegraph_fill_node(NodegraphFill* fill, NodegraphViewNode node) {
    ecs* world = fill->world;
    const entity list = fill->list;
    const int2 center = nodegraph_node_position(world, fill->layout, node);
    const int width = node.width - 20;
    char label[256];
    nodegraph_step_label(world, node.node, label, sizeof(label));
    spawn_nodegraph_role_button(world, list, label, (int2) { center.x, center.y + nodegraph_title_offset },
        (int2) { node.width - 4, fill->layout.panel.y }, nodegraph_view_font, zox_alignment_left,
        nodegraph_terminal(world, node.node) ? zox_id(PanelExit) : zox_id(PanelHeader), node.node);
    nodegraph_exec_socket(world, list, (int2) { center.x - node.width / 2, center.y }, node.node, 0, 0);
    nodegraph_exec_socket(world, list, (int2) { center.x + node.width / 2, center.y }, node.node, 1,
        fill->source == node.node);
    const int rows = nodegraph_fill_pins(fill, node, center);
    NodegraphPropertyMeasure measure = { 0 };
    model_nodegraph_property_rows(world, node.node, nodegraph_measure_property, &measure);
    NodegraphPropertyDraw properties = { world, list, node.node,
        { center.x, center.y - (rows + 1) * nodegraph_pin_step }, width, measure.caption };
    if (measure.count) {
        const entity header = spawn_nodegraph_role_button(world, list, node.properties_open ? "Properties -" : "Properties +",
            properties.at, (int2) { width, fill->layout.pin.y }, nodegraph_pin_font, zox_alignment_left,
            zox_id(PanelCaption), 0);
        zox_set_link(world, header, NodegraphPropertyLink, node.node);
        zox_setv(header, ClickEvent, &button_event_nodegraph_properties);
        properties.at.y -= nodegraph_pin_step;
        if (node.properties_open) {
            model_nodegraph_property_rows(world, node.node, nodegraph_draw_property, &properties);
        }
    }
    int below = center.y - properties.at.y - nodegraph_pin_step / 2;
    const entity snapshot = fill->steps_shown ? find_node_snapshot(world, fill->preview, node.node) : 0;
    const SoundData* sound = snapshot ? zox_get(snapshot, SoundData) : NULL;
    if (sound) {
        const int2 size = { width, nodegraph_wave_size.y };
        spawn_nodegraph_wave(world, list, node.node, sound, (int2) { center.x, center.y - below - size.y / 2 - 4 }, size);
        below += size.y + 12;
    }
    const entity icon = snapshot ? zox_get_link(world, snapshot, TextureLink) : 0;
    // a step that drew nothing has none
    if (nodegraph_snapshot_visible(icon ? zox_get(icon, TextureData) : NULL)) {
        const byte selected = node.node == fill->selected;
        const int size = nodegraph_view_icon * (1 + selected);
        const entity image = nodegraph_fill_image(fill, (int2) { center.x, center.y - below - size / 2 - 8 }, width, size,
            4 + selected * 2, icon);
        zox_add(image, NodegraphStepIcon);
        below += size + 16;
    }
    const int upper = nodegraph_title_offset + fill->layout.panel.y / 2;
    const entity card = spawn_styled_panel(world, list, (int2) { center.x, center.y + (upper - below) / 2 },
        (int2) { node.width, upper + below }, zox_id(PanelSurface), 6);
    zox_add(card, NodegraphCard);
    nodegraph_view_layer(world, list, card, 2);
}

// the graph's start button, wired to the nodes it starts at
static void nodegraph_fill_start(NodegraphFill* fill) {
    ecs* world = fill->world;
    const entity root = fill->root;
    const int2 at = nodegraph_start_position(fill->layout, fill->variables->size);
    const entity button = spawn_nodegraph_role_button(world, fill->list, "Start", at, fill->layout.variables,
        nodegraph_view_font, zox_alignment_centre, zox_id(PanelEntry), root);
    zox_setv(button, ClickEvent, &button_event_nodegraph_start);
    const int2 socket = { at.x + fill->layout.variables.x / 2, at.y };
    nodegraph_exec_socket(world, fill->list, socket, root, 1, fill->source == root);
    zox_each_link(world, root, NodeLink, next) {
        const size_t i = nodegraph_view_index(fill->nodes, next);
        if (i < fill->linked) {
            const NodegraphViewNode node = fill->nodes->data[i];
            const int2 center = nodegraph_node_position(world, fill->layout, node);
            const int2 end = { center.x - node.width / 2, center.y };
            const int gutter = socket.x + 20;
            const int2 points[] = { socket, { gutter, socket.y }, { gutter, end.y }, end };
            spawn_panel_wire(world, fill->list, points, 4, nodegraph_socket_color, fill->layer);
        }
    }
}

// each node's wires to the next ones
static void nodegraph_fill_execution(NodegraphFill* fill) {
    ecs* world = fill->world;
    for (size_t i = 0; i < fill->nodes->size; i++) {
        const NodegraphViewNode node = fill->nodes->data[i];
        zox_each_link(world, node.node, NodeLink, next) {
            const size_t j = nodegraph_view_index(fill->nodes, next);
            if (j < fill->nodes->size) {
                int2 points[6];
                nodegraph_execution_route(world, fill->layout, node, fill->nodes->data[j], points);
                const color tint = zox_has(next, NodeTrue) ? color_green : zox_has(next, NodeFalse) ? color_red :
                    nodegraph_execution_color;
                spawn_panel_wire(world, fill->list, points, 6, tint, fill->layer);
            }
        }
    }
}

// the graph's variables down the left, the chosen one's value in a field under it
static void nodegraph_fill_variables(NodegraphFill* fill) {
    ecs* world = fill->world;
    const int2 size = fill->layout.variables;
    char label[256];
    for (size_t i = 0; i < fill->variables->size; i++) {
        const entity variable = fill->variables->data[i];
        const byte chosen = variable == fill->source;
        nodegraph_variable_label(world, variable, label, sizeof(label));
        const int2 at = { fill->layout.left, ((int) fill->variables->size - 1) * 36 - (int) i * 72 };
        const entity panel = spawn_nodegraph_view_button(world, fill->list, label, at, size, nodegraph_view_font,
            chosen ? color_white : nodegraph_variable_color, variable, 4);
        zox_setv(panel, ClickEvent, &button_event_nodegraph_variable);
        const int2 socket = { at.x + size.x / 2, at.y };
        // a reference's type is what it's wired to
        NodegraphPinInfo info = nodegraph_pin_info(world, variable);
        for (size_t p = 0; !info.type && p < fill->pins->size; p++) {
            const entity pin = fill->pins->data[p].e;
            if (zox_has(pin, NodeInput) && zox_get_link(world, pin, VariableLink) == variable) {
                info = nodegraph_pin_info(world, pin);
            }
        }
        nodegraph_action_socket(world, fill->list, socket, info.tint, variable,
            (ClickEvent) { button_event_nodegraph_variable });
        NodegraphViewPlace_array_d_add(fill->pins, ((NodegraphViewPlace) { variable, socket }));
        nodegraph_variable_value(world, variable, label, sizeof(label));
        if (chosen && label[0]) {
            nodegraph_spawn_pin_value(world, fill->list, fill->canvas, variable, label,
                (int2) { at.x, at.y - fill->layout.panel.y - 6 }, size, nodegraph_view_font);
        }
    }
}

// the preview's result right of the graph, wired from the node that made it
static void nodegraph_fill_result(NodegraphFill* fill) {
    ecs* world = fill->world;
    const NodegraphViewLayout layout = fill->layout;
    const entity result = fill->preview ? zox_get_link(world, fill->preview, TextureLink) : 0;
    const TextureData* pixels = result ? zox_get(result, TextureData) : NULL;
    if (!pixels || !pixels->length || !fill->linked) {
        return;
    }
    // the last step its stack runs, else the furthest column's
    size_t output = 0;
    for (size_t i = 1; i < fill->linked; i++) {
        if (fill->nodes->data[i].column >= fill->nodes->data[output].column) {
            output = i;
        }
    }
    const GraphStack* stack = zox_get(fill->root, GraphStack);
    if (stack && stack->count) {
        const size_t last = nodegraph_view_index(fill->nodes, stack->steps[stack->count - 1].node);
        output = last < fill->linked ? last : output;
    }
    const NodegraphViewNode node = fill->nodes->data[output];
    const int2 from = nodegraph_node_position(world, layout, node);
    const int2 at = { layout.right, from.y };
    const int2 start = { from.x + node.width / 2, from.y };
    const int2 end = { at.x - layout.result.x / 2, at.y };
    if (node.column % nodegraph_view_wrap == int_min(layout.columns, nodegraph_view_wrap) - 1) {
        spawn_panel_wire(world, fill->list, (int2[]) { start, end }, 2, nodegraph_execution_color, fill->layer);
    } else {
        const int gutter = start.x + 18;
        const int lane = from.y - (layout.rows - 1 - node.row) * layout.stride.y - layout.below - 24;
        const int2 points[] = { start, { gutter, from.y }, { gutter, lane }, { end.x - 16, lane }, { end.x - 16, end.y }, end };
        spawn_panel_wire(world, fill->list, points, 6, nodegraph_execution_color, fill->layer);
    }
    nodegraph_view_socket(world, fill->list, end, nodegraph_execution_color);
    const int body = nodegraph_result_icon + 20;
    const entity card = spawn_styled_panel(world, fill->list, (int2) { at.x, at.y - body / 2 },
        (int2) { layout.result.x, layout.result.y + body }, zox_id(PanelSurface), 6);
    nodegraph_view_layer(world, fill->list, card, 2);
    spawn_nodegraph_role_button(world, fill->list, "Result", at, (int2) { layout.result.x - 4, layout.result.y },
        nodegraph_view_font, zox_alignment_centre, zox_id(PanelHeader), 0);
    nodegraph_fill_image(fill, (int2) { at.x, at.y - layout.result.y / 2 - body / 2 }, layout.result.x - 16,
        nodegraph_result_icon, 4, result);
}

// a value's wire to each wired input: straight across to the next column, else round under the rows
static void nodegraph_fill_wires(NodegraphFill* fill) {
    ecs* world = fill->world;
    const NodegraphViewLayout layout = fill->layout;
    const int top = (layout.bands - 1) * layout.rows * layout.stride.y / 2;
    int wire = 0;
    for (size_t i = 0; i < fill->pins->size; i++) {
        const NodegraphViewPlace pin = fill->pins->data[i];
        const entity wired = zox_has(pin.e, NodeInput) ? zox_get_link(world, pin.e, VariableLink) : 0;
        int2 from;
        if (!wired || !nodegraph_view_find(fill->pins, wired, &from)) {
            continue;
        }
        const int2 to = pin.position;
        const color tint = nodegraph_pin_info(world, pin.e).tint;
        const int offset = 10 + wire++ * 3;
        const int incoming = to.x - offset, outgoing = from.x + offset;
        // a variable's: before the first column
        const size_t source = nodegraph_view_index(fill->nodes, zox_get_parent(world, wired));
        const size_t target = nodegraph_view_index(fill->nodes, zox_get_parent(world, pin.e));
        const int first = source < fill->nodes->size ? fill->nodes->data[source].column : -1;
        const int last = target < fill->nodes->size ? fill->nodes->data[target].column : 0;
        const int first_band = first < 0 ? -1 : first / nodegraph_view_wrap, last_band = last / nodegraph_view_wrap;
        if (first_band == last_band && last == first + 1 && outgoing < incoming) {
            const int2 points[] = { from, { outgoing, from.y }, { outgoing, to.y }, to };
            spawn_panel_wire(world, fill->list, points, 4, tint, fill->layer);
            continue;
        }
        const int source_lane = top - (int_max(0, first_band) * layout.rows + layout.rows - 1) * layout.stride.y -
            layout.below - 12 - offset;
        const int target_lane = top - (last_band * layout.rows + layout.rows - 1) * layout.stride.y -
            layout.below - 12 - offset;
        if (source_lane == target_lane) {
            const int2 points[] = { from, { outgoing, from.y }, { outgoing, source_lane }, { incoming, source_lane },
                { incoming, to.y }, to };
            spawn_panel_wire(world, fill->list, points, 6, tint, fill->layer);
            continue;
        }
        // between bands: round their left
        const int corridor = layout.left + layout.variables.x / 2 + offset;
        const int2 points[] = { from, { outgoing, from.y }, { outgoing, source_lane }, { corridor, source_lane },
            { corridor, target_lane }, { incoming, target_lane }, { incoming, to.y }, to };
        spawn_panel_wire(world, fill->list, points, 8, tint, fill->layer);
    }
}

// a capture's title over it: the graph's name and seed
static void nodegraph_fill_title(NodegraphFill* fill, lint seed) {
    ecs* world = fill->world;
    const NodegraphViewLayout layout = fill->layout;
    char name[80], label[256];
    get_editor_entity_label(world, fill->root, name, sizeof(name));
    snprintf(label, sizeof(label), "%s  /  seed %lld", name, (long long) seed);
    const int2 at = { (layout.left + layout.right) / 2,
        int_max((layout.bands - 1) * layout.rows * layout.stride.y / 2 + 120, (int) fill->variables->size * 36 + 32) };
    spawn_nodegraph_view_button(world, fill->list, label, at, (int2) { nodegraph_label_width(label, 18), 32 }, 18,
        editor_button_outline, fill->root, 4);
}

// fills the window's pan view with the graph: its nodes and their pins, links, wires and variables, its created nodes
//  not linked yet in a column before the starts
void fill_nodegraph_view(ecs* world, entity list, entity root) {
    const entity window = zox_get_parent_by_id(world, list, zox_id(NodegraphUI));
    NodegraphFill fill = {
        .world = world, .list = list, .root = root, .canvas = zox_get_parent_by_id(world, list, zox_id(Canvas)),
        .source = window ? zox_get_link(world, window, NodegraphSourceLink) : 0,
        .preview = window ? zox_get_link(world, window, NodegraphPreviewLink) : 0,
        .selected = window ? zox_get_link(world, window, NodegraphSelectedLink) : 0,
        .layer = zox_getv(list, Layer) + 3, .steps_shown = window && !zox_has(window, NodegraphStepsHidden),
        .nodes = nodegraph_view_collect(world, root), .variables = zox_children_collect(world, root, zox_id(NodeVariable)),
        .pins = create_NodegraphViewPlace_array_d(initial_dynamic_array_size),
    };
    fill.linked = fill.nodes->size;
    nodegraph_view_collect_loose(world, root, fill.nodes);
    const int preview_room = fill.steps_shown && fill.preview ? nodegraph_preview_room(world, root, fill.selected != 0) : 0;
    fill.layout = nodegraph_view_measure(world, fill.nodes, fill.variables, preview_room, window);
    if (window && zox_has(window, NodegraphCapture)) {
        nodegraph_fill_title(&fill, zox_getv(window, NodegraphPreviewSeed));
    }
    for (size_t i = 0; i < fill.nodes->size; i++) {
        nodegraph_fill_node(&fill, fill.nodes->data[i]);
    }
    if (zox_has(root, NodeGraph)) {
        nodegraph_fill_start(&fill);
    }
    nodegraph_fill_execution(&fill);
    nodegraph_fill_variables(&fill);
    nodegraph_fill_result(&fill);
    nodegraph_fill_wires(&fill);
    dispose_NodegraphViewPlace_array_d(fill.pins);
    dispose_entity_array_d(fill.variables);
    dispose_NodegraphViewNode_array_d(fill.nodes);
}
