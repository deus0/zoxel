typedef struct {
    int columns, rows, bands, below, wire_space;
    int2 stride, panel, pin, variables, result;
    int left, right;
} NodegraphViewLayout;

// a pin's or a variable's place, for the wires to it
typedef struct {
    entity e;
    int2 position;
} NodegraphViewPlace;

zoxel_dynamic_array(NodegraphViewPlace)

static int nodegraph_label_width(const char* label, int font) {
    return calculate_zext_size((const byte*) label, strlen(label), font, (byte2) { 4, 2 }, default_line_padding).x + 12;
}

typedef struct { int count, caption, value; } NodegraphPropertyMeasure;

static void nodegraph_measure_property(entity component, const char* label, const char* value, byte toggle, void* context) {
    (void) component;
    NodegraphPropertyMeasure* measure = context;
    measure->count++;
    const int label_width = nodegraph_label_width(label, nodegraph_pin_font);
    const int value_width = nodegraph_label_width(toggle ? "Off" : value, nodegraph_pin_font);
    measure->caption = int_max(measure->caption, label_width);
    measure->value = int_max(measure->value, value_width);
}

static NodegraphViewLayout nodegraph_view_measure(ecs* world, NodegraphViewNode_array_d* nodes,
    const entity_array_d* variables, int preview_room, entity window)
{
    NodegraphViewLayout layout = { .panel = nodegraph_view_panel, .pin = nodegraph_view_pin, .variables = nodegraph_view_panel };
    int rows = 0;
    char label[256];
    for (size_t i = 0; i < nodes->size; i++) {
        NodegraphViewNode* node = &nodes->data[i];
        layout.columns = int_max(layout.columns, node->column + 1);
        layout.rows = int_max(layout.rows, node->row + 1);
        nodegraph_step_label(world, node->node, label, sizeof(label));
        node->width = int_max(nodegraph_view_panel.x, nodegraph_label_width(label, nodegraph_view_font));
        NodegraphPropertyMeasure measure = { 0 };
        model_nodegraph_property_rows(world, node->node, nodegraph_measure_property, &measure);
        node->properties_open = !window || !ecs_has_pair(world, window, zox_id(NodegraphCollapsedLink), node->node);
        if (measure.count) {
            node->width = int_max(node->width, nodegraph_label_width("Properties +", nodegraph_pin_font));
            if (node->properties_open) {
                node->width = int_max(node->width, measure.caption + measure.value + 28);
            }
        }
        if (find_node_pin(world, node->node, zox_id(NodeOutput), zox_id(PinSound)) || zox_has(node->node, SoundOutputNode)) {
            node->width = int_max(node->width, nodegraph_wave_size.x + 28);     // its wave
        }
        int pins = 0;
        for (int side = 0; side < 2; side++) {
            entity_array_d* children = zox_children_collect(world, node->node, side ? zox_id(NodeOutput) : zox_id(NodeInput));
            node->pin_width[side] = 0;
            pins = int_max(pins, children->size);
            for (size_t p = 0; p < children->size; p++) {
                const entity pin = children->data[p];
                const NodegraphPinInfo info = nodegraph_pin_info(world, pin);
                int width;
                if (info.editable) {
                    nodegraph_pin_caption(world, pin, info, label, sizeof(label));
                    width = nodegraph_label_width(label, nodegraph_pin_font) + 4;
                    nodegraph_variable_value(world, pin, label, sizeof(label));
                    int value_width = nodegraph_label_width(label, nodegraph_pin_font);
                    byte count;
                    const char* const* options = nodegraph_value_options(world, pin, &count);
                    for (byte i = 0; i < count; i++) {
                        value_width = int_max(value_width, nodegraph_label_width(options[i], nodegraph_pin_font) + 20);
                    }
                    width += value_width;
                } else {
                    nodegraph_pin_label(world, pin, info, label, sizeof(label));
                    width = nodegraph_label_width(label, nodegraph_pin_font);
                }
                node->pin_width[side] = int_max(node->pin_width[side], width);
                if (!side && zox_get_link(world, children->data[p], VariableLink)) {
                    layout.wire_space += 3;
                }
            }
            dispose_entity_array_d(children);
        }
        node->width = int_max(node->width, node->pin_width[0] + node->pin_width[1] + 32);
        layout.panel.x = int_max(layout.panel.x, node->width);
        rows = int_max(rows, pins + (node->properties_open ? measure.count : 0) + (measure.count > 0));
    }
    for (size_t i = 0; i < variables->size; i++) {
        nodegraph_variable_label(world, variables->data[i], label, sizeof(label));
        layout.variables.x = int_max(layout.variables.x, nodegraph_label_width(label, nodegraph_view_font));
    }
    layout.columns = int_max(1, layout.columns);
    layout.rows = int_max(1, layout.rows);
    layout.bands = (layout.columns + nodegraph_view_wrap - 1) / nodegraph_view_wrap;
    layout.below = layout.pin.y / 2 + rows * nodegraph_pin_step + preview_room + 20;
    layout.stride = (int2) { layout.panel.x + 56 + 2 * layout.wire_space,
        layout.below + nodegraph_title_offset + layout.panel.y / 2 + 56 + layout.wire_space };
    const int edge = (int_min(layout.columns, nodegraph_view_wrap) - 1) * layout.stride.x / 2;
    const int clearance = layout.panel.x / 2 + 50 + layout.wire_space;
    layout.left = -edge - clearance - layout.variables.x / 2;
    layout.result = (int2) { int_max(nodegraph_label_width("Result", nodegraph_view_font), nodegraph_result_icon + 24),
        layout.panel.y };
    layout.right = edge + clearance + layout.result.x / 2;
    for (size_t i = 0; i < nodes->size; i++) {
        const NodegraphViewNode node = nodes->data[i];
        if (zox_has(node.node, NodegraphPlace)) {
            const int x = zox_getv(node.node, NodegraphPlace).x;
            layout.left = int_min(layout.left, x - node.width / 2 - 50 - layout.wire_space - layout.variables.x / 2);
            layout.right = int_max(layout.right, x + node.width / 2 + 50 + layout.wire_space + layout.result.x / 2);
        }
    }
    return layout;
}

static int2 nodegraph_layout_place(NodegraphViewLayout layout, NodegraphViewNode node) {
    const int column = node.column % nodegraph_view_wrap;
    const int band = node.column / nodegraph_view_wrap;
    return (int2) {
        column * layout.stride.x - (int_min(layout.columns, nodegraph_view_wrap) - 1) * layout.stride.x / 2,
        ((layout.bands - 1) * layout.rows * layout.stride.y / 2) -
            (band * layout.rows + node.row) * layout.stride.y
    };
}

static int2 nodegraph_pin_socket(NodegraphViewNode node, int2 center, byte output, int row) {
    return (int2) { center.x + (output ? 1 : -1) * (node.width / 2), center.y - nodegraph_pin_step * (row + 1) };
}

static int2 nodegraph_node_position(ecs* world, NodegraphViewLayout layout, NodegraphViewNode node) {
    return zox_has(node.node, NodegraphPlace) ? zox_getv(node.node, NodegraphPlace) : nodegraph_layout_place(layout, node);
}

static int2 nodegraph_start_position(NodegraphViewLayout layout, int variables) {
    return (int2) { layout.left, int_max((layout.bands - 1) * layout.rows * layout.stride.y / 2, variables * 36) + 48 };
}

static int2 nodegraph_view_capture_size(ecs* world, entity graph, int preview_room) {
    NodegraphViewNode_array_d* nodes = nodegraph_view_collect(world, graph);
    nodegraph_view_collect_loose(world, graph, nodes);
    entity_array_d* variables = zox_children_collect(world, graph, zox_id(NodeVariable));
    const NodegraphViewLayout layout = nodegraph_view_measure(world, nodes, variables, preview_room, 0);
    char title[80];
    get_editor_entity_label(world, graph, title, sizeof(title));
    const int top = (layout.bands - 1) * layout.rows * layout.stride.y / 2;
    const int high = int_max(146, int_max(top, (int) variables->size * 36) + 136);
    const int low = -int_max(top + (layout.rows - 1) * layout.stride.y +
        int_max(layout.below + 40 + layout.wire_space, nodegraph_result_icon + 52),
        (int) variables->size * 36);
    int2 size = {
        int_max(layout.right - layout.left + layout.variables.x / 2 + layout.result.x / 2 + 80,
            nodegraph_label_width(title, 18) + 440),
        high - low + 110
    };
    for (size_t i = 0; i < nodes->size; i++) {
        const NodegraphViewNode node = nodes->data[i];
        if (zox_has(node.node, NodegraphPlace)) {
            const int2 at = zox_getv(node.node, NodegraphPlace);
            size.x = int_max(size.x, 2 * abs(at.x) + node.width + 96);
            size.y = int_max(size.y, 2 * (abs(at.y) + layout.below + 64));
        }
    }
    dispose_entity_array_d(variables);
    dispose_NodegraphViewNode_array_d(nodes);
    return size;
}

static void nodegraph_execution_route(ecs* world, NodegraphViewLayout layout, NodegraphViewNode from,
    NodegraphViewNode to, int2* points)
{
    const int2 a = nodegraph_node_position(world, layout, from), b = nodegraph_node_position(world, layout, to);
    const int2 start = { a.x + from.width / 2, a.y };
    const int2 end = { b.x - to.width / 2, b.y };
    const int gutter = start.x + 18 + layout.wire_space;
    const byte adjacent = to.column == from.column + 1 &&
        from.column / nodegraph_view_wrap == to.column / nodegraph_view_wrap && end.x > gutter;
    points[0] = start;
    points[1] = (int2) { gutter, start.y };
    if (adjacent && start.y == end.y) {
        for (int i = 1; i < 5; i++) {
            points[i] = start;
        }
    } else if (!adjacent) {
        const int from_bottom = a.y - (layout.rows - 1 - from.row) * layout.stride.y;
        const int lane = from_bottom - layout.below - 40 - layout.wire_space;
        const int incoming = end.x - 18 - layout.wire_space;
        points[2] = (int2) { gutter, lane };
        points[3] = (int2) { incoming, lane };
        points[4] = (int2) { incoming, end.y };
    } else {
        points[2] = (int2) { gutter, end.y };
        points[3] = points[2];
        points[4] = points[2];
    }
    points[5] = end;
}

