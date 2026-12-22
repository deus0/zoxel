// The nodegraph window: a graph's nodes as panels and its links as lines, in a pan view (ui fun/pan.c: right drag
//  pans, the wheel zooms), its variables down the left
//  - opened from the inspector's "open graph" row on a nodegraph or a node in one (get_nodegraph_root)
//  - laid out from the graph's starts: a column a step along, each node once, in the column it's first reached,
//    wrapping into bands past 8 columns
//  - a panel's click inspects its node; a link to a NodeTrue node is green, to a NodeFalse red
//  - pins on its panels' edges (inputs left, outputs right) and wires to them: click an output or a variable, then an
//    input, to wire it (a created node goes in just before the node it feeds)
//  - a right click (released without dragging) opens a create menu: a variable, or a kind of node a module registered
//    (add_node_kind: models' "shape3"); a created node sits where the right click was (NodegraphPlace) until wired
//  - a model graph's preview (node_preview_spawn): run on a model of its own, each node's step an icon beneath it, the
//    clicked node's bigger; its menu has its next seed and folds the icons away
//  - a right click on a node or variable: delete it; a variable clicked: its value to type in under it (Enter sets it)
//  - its menu saves the graph to res/graphs/<name>.graph (nodes/fun/save.c) and opens the saved one
#define nodegraph_view_max 128
#define nodegraph_view_panel ((int2) { 120, 28 })
#define nodegraph_view_font 16
#define nodegraph_view_icon 56
#define nodegraph_title_offset 24

// the graph e is in: its NodeGraph ancestor, else its topmost node (a graph that's only its first node)
entity get_nodegraph_root(ecs* world, entity e) {
    entity root = 0;
    for (int depth = 0; zox_valid(e) && depth < 1024; depth++, e = zox_get_parent(world, e)) {
        if (zox_has(e, NodeGraph)) {
            return e;
        }
        if (zox_has(e, Node)) {
            root = e;
        } else if (root) {
            break;
        }
    }
    return root;
}

typedef struct {
    entity node;
    int column;
    int row;
    int width;
    int pin_width[2];
} NodegraphViewNode;

zoxel_dynamic_array(NodegraphViewNode)

static void nodegraph_view_add(NodegraphViewNode_array_d* nodes, entity node, int column) {
    int row = 0;
    for (size_t i = 0; i < nodes->size; i++) {
        if (nodes->data[i].node == node) {
            return;
        }
        row += nodes->data[i].column == column;
    }
    NodegraphViewNode_array_d_add(nodes, ((NodegraphViewNode) { .node = node, .column = column, .row = row }));
}

static size_t nodegraph_view_index(const NodegraphViewNode_array_d* nodes, entity node) {
    size_t i = 0;
    while (i < nodes->size && nodes->data[i].node != node) {
        i++;
    }
    return i;
}

// A shared successor goes after all its predecessors. Cyclic graphs keep the
// breadth-first layout, including their visibly backward edges.
static void nodegraph_view_rank(ecs* world, NodegraphViewNode_array_d* nodes) {
    if (!nodes->size) {
        return;
    }
    int* incoming = calloc(nodes->size, sizeof(int));
    int* rank = calloc(nodes->size, sizeof(int));
    if (!incoming || !rank) {
        free(rank);
        free(incoming);
        return;
    }
    for (size_t i = 0; i < nodes->size; i++) {
        zox_each_link(world, nodes->data[i].node, NodeLink, next) {
            incoming[nodegraph_view_index(nodes, next)]++;
        }
    }
    size_t visited = 0;
    for (; visited < nodes->size; visited++) {
        size_t i = 0;
        while (i < nodes->size && incoming[i]) {
            i++;
        }
        if (i == nodes->size) {
            break;
        }
        incoming[i] = -1;
        zox_each_link(world, nodes->data[i].node, NodeLink, next) {
            const size_t j = nodegraph_view_index(nodes, next);
            rank[j] = int_max(rank[j], rank[i] + 1);
            incoming[j]--;
        }
    }
    if (visited == nodes->size) {
        memset(incoming, 0, nodes->size * sizeof(int));
        for (size_t i = 0; i < nodes->size; i++) {
            nodes->data[i].column = rank[i];
            nodes->data[i].row = incoming[rank[i]]++;
        }
    }
    free(rank);
    free(incoming);
}

static NodegraphViewNode_array_d* nodegraph_view_collect(ecs* world, entity root) {
    NodegraphViewNode_array_d* nodes = create_NodegraphViewNode_array_d(initial_dynamic_array_size);
    if (zox_has(root, NodeGraph)) {
        zox_each_link(world, root, NodeLink, start) {
            nodegraph_view_add(nodes, start, 0);
        }
    } else if (zox_valid(root)) {
        nodegraph_view_add(nodes, root, 0);
    }
    for (size_t i = 0; i < nodes->size; i++) {
        const NodegraphViewNode node = nodes->data[i];
        zox_each_link(world, node.node, NodeLink, next) {
            nodegraph_view_add(nodes, next, node.column + 1);
        }
    }
    nodegraph_view_rank(world, nodes);
    return nodes;
}

int get_nodegraph_view_nodes(ecs* world, entity root, NodegraphViewNode* nodes, int max) {
    NodegraphViewNode_array_d* collected = nodegraph_view_collect(world, root);
    const int count = int_min(max, collected->size);
    memcpy(nodes, collected->data, count * sizeof(*nodes));
    dispose_NodegraphViewNode_array_d(collected);
    return count;
}

#define nodegraph_view_wrap 8

void nodegraph_window_refresh(ecs* world, entity window);

// a node clicked: inspected, and selected (its step drawn bigger)
void button_event_nodegraph_node(ecs* world, ClickEventData event) {
    if (!zox_has(event.clicked, Target)) {
        return;
    }
    const entity node = zox_getv(event.clicked, Target);
    inspector_select_target(world, event.clicker, node);
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    if (window && zox_has(node, Node)) {
        zox_set_link(world, window, NodegraphSelectedLink, node);
        nodegraph_window_refresh(world, window);
    }
}

// a variable's value as text ("" for none: a reference), as its value field reads it back (nodegraph_variable_parse)
static void nodegraph_variable_value(ecs* world, entity variable, char* text, uint size) {
    text[0] = 0;
    if (zox_has(variable, IntValue)) {
        snprintf(text, size, "%i", zox_getv(variable, IntValue));
    } else if (zox_has(variable, ByteValue)) {
        snprintf(text, size, "%u", zox_getv(variable, ByteValue));
    } else if (zox_has(variable, FloatValue)) {
        snprintf(text, size, "%.9g", zox_getv(variable, FloatValue));
    } else if (zox_has(variable, Int3Value)) {
        const int3 v = zox_getv(variable, Int3Value);
        snprintf(text, size, "%i %i %i", v.x, v.y, v.z);
    } else if (zox_has(variable, Byte3Value)) {
        const byte3 v = zox_getv(variable, Byte3Value);
        snprintf(text, size, "%u %u %u", v.x, v.y, v.z);
    } else if (zox_has(variable, Float3Value)) {
        const float3 v = zox_getv(variable, Float3Value);
        snprintf(text, size, "%.9g %.9g %.9g", v.x, v.y, v.z);
    } else if (zox_has(variable, ColorValue)) {
        const color v = zox_getv(variable, ColorValue);
        snprintf(text, size, "%u %u %u %u", v.r, v.g, v.b, v.a);
    }
}

static byte nodegraph_parse_values(const char* text, double* values, int count, double low, double high, byte integral) {
    for (int i = 0; i < count; i++) {
        char* end;
        values[i] = integral ? strtod(text, &end) : strtof(text, &end);
        if (end == text || !isfinite(values[i]) || values[i] < low || values[i] > high ||
            (integral && trunc(values[i]) != values[i]) || (*end && !isspace((unsigned char) *end))) {
            return 0;
        }
        text = end;
    }
    while (isspace((unsigned char) *text)) {
        text++;
    }
    return !*text;
}

// A value change is committed only once the whole typed field has been read.
byte nodegraph_variable_parse(ecs* world, entity variable, const char* text) {
    double v[4];
    if (zox_has(variable, IntValue) && nodegraph_parse_values(text, v, 1, INT_MIN, INT_MAX, 1)) {
        zox_setv(variable, IntValue, v[0]);
    } else if (zox_has(variable, ByteValue) && nodegraph_parse_values(text, v, 1, 0, UINT8_MAX, 1)) {
        zox_setv(variable, ByteValue, v[0]);
    } else if (zox_has(variable, FloatValue) && nodegraph_parse_values(text, v, 1, -FLT_MAX, FLT_MAX, 0)) {
        zox_setv(variable, FloatValue, v[0]);
    } else if (zox_has(variable, Int3Value) && nodegraph_parse_values(text, v, 3, INT_MIN, INT_MAX, 1)) {
        zox_setv(variable, Int3Value, ((int3) { v[0], v[1], v[2] }));
    } else if (zox_has(variable, Byte3Value) && nodegraph_parse_values(text, v, 3, 0, UINT8_MAX, 1)) {
        zox_setv(variable, Byte3Value, ((byte3) { v[0], v[1], v[2] }));
    } else if (zox_has(variable, Float3Value) && nodegraph_parse_values(text, v, 3, -FLT_MAX, FLT_MAX, 0)) {
        zox_setv(variable, Float3Value, ((float3) { v[0], v[1], v[2] }));
    } else if (zox_has(variable, ColorValue) && nodegraph_parse_values(text, v, 4, 0, UINT8_MAX, 1)) {
        zox_setv(variable, ColorValue, ((color) { v[0], v[1], v[2], v[3] }));
    } else {
        return 0;
    }
    return 1;
}

// a variable's row: its name and value
static void nodegraph_variable_label(ecs* world, entity variable, char* text, uint size) {
    char value[64];
    nodegraph_variable_value(world, variable, value, sizeof(value));
    const char* name = zox_has(variable, ZoxName) ? zox_getv(variable, ZoxName) : "?";
    const entity asset = zox_get_link(world, variable, ValueLink);
    if (value[0]) {
        snprintf(text, size, "%s: %s", name, value);
    } else if (zox_valid(asset)) {
        if (zox_has(asset, ZoxName)) {
            get_editor_entity_label(world, asset, value, sizeof(value));
        } else {
            snprintf(value, sizeof(value), "%s", zox_has(asset, VoxelNode) ? "Voxels" :
                (zox_has(asset, Shape3) || zox_has(asset, Shape2)) ? "Shape" : "Reference");
        }
        snprintf(text, size, "%s: %s", name, value);
    } else {
        snprintf(text, size, "%s", name);
    }
}

static void nodegraph_view_layer(ecs* world, entity list, entity element, byte above) {
    zox_setv(element, Layer, zox_getv(list, Layer) + above);
    zox_setv(element, BonusLayer, above - 1);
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

// a pin's button on a panel's edge (an input left, an output right): clicked, it wires (button_event_nodegraph_pin)
#define nodegraph_view_pin ((int2) { 76, 22 })
#define nodegraph_pin_font 13
#define nodegraph_pin_step 28
void button_event_nodegraph_pin(ecs* world, ClickEventData event);
void button_event_nodegraph_variable(ecs* world, ClickEventData event);
void button_event_nodegraph_create(ecs* world, ClickEventData event);
void nodegraph_window_preview(ecs* world, entity window, entity graph, lint seed);

static void nodegraph_spawn_value_field(ecs* world, entity list, entity target, const char* value,
    int2 position, int2 size, byte font)
{
    const byte layer = zox_getv(list, Layer) + 5;
    const entity2 field = spawn_button(world, prefab_button, list, value, position, size, float2_half,
        zox_alignment_centre, font, (byte2) { 4, 2 }, editor_button_fill, color_white,
        editor_color_font, editor_color_fonto);
    zox_add(field.x, TextLabel);
    zox_add(field.x, TextInput);
    zox_add(field.x, TextInputSubmit);
    zox_add(field.x, NodegraphValueField);
    zox_setv(field.x, Target, target);
    zox_setv(field.x, ClickEvent, &on_click_input_field);
    nodegraph_view_layer(world, list, field.x, 5);
    zox_setv(field.y, Layer, layer + 1);
    zox_add(field.y, TextFit);
    zox_setv(field.y, TextFitFontSize, font);
    zox_setv(field.y, TextFitWidth, size.x);
}

typedef struct {
    const char* type;
    color tint;
    entity source;
    byte editable;
} NodegraphPinInfo;

static NodegraphPinInfo nodegraph_pin_info(ecs* world, entity pin) {
    const entity source = zox_get_link(world, pin, VariableLink);
    const entity value = source ? source : pin;
    const byte input = zox_has(pin, NodeInput);
    const entity asset = zox_get_link(world, value, ValueLink);
    const byte editable = input && !source && !asset;
    if (zox_has(value, ColorValue)) {
        return (NodegraphPinInfo) { "RGBA", { 235, 145, 200, 255 }, source, editable };
    }
    if (zox_has(value, Int3Value) || zox_has(value, Byte3Value) || zox_has(value, Float3Value)) {
        return (NodegraphPinInfo) { "Vec3", { 174, 149, 248, 255 }, source, editable };
    }
    if (zox_has(value, FloatValue)) {
        return (NodegraphPinInfo) { "Float", { 109, 220, 175, 255 }, source, editable };
    }
    if (zox_has(value, ByteValue) || zox_has(value, IntValue)) {
        return (NodegraphPinInfo) { "Int", { 112, 188, 247, 255 }, source, editable };
    }
    if (zox_has(pin, PinTexture)) {
        return (NodegraphPinInfo) { "Texture", { 245, 192, 110, 255 }, source, 0 };
    }
    if (zox_has(pin, PinSource) || zox_has(pin, PinDetail) || (asset && zox_has(asset, VoxelNode))) {
        return (NodegraphPinInfo) { "Voxels", { 222, 146, 127, 255 }, source, 0 };
    }
    if (zox_has(pin, PinShape) || zox_has(pin, PinCutout) || zox_has(pin, PinWfcContain) || zox_has(pin, PinWfcFill) ||
        (asset && (zox_has(asset, Shape3) || zox_has(asset, Shape2)))) {
        return (NodegraphPinInfo) { "Shape", { 238, 171, 104, 255 }, source, 0 };
    }
    return (NodegraphPinInfo) { asset ? "Ref" : NULL, { 155, 162, 183, 255 }, source, 0 };
}

static void nodegraph_pin_label(ecs* world, entity pin, NodegraphPinInfo info, char* label, uint size) {
    char name[80], value[80];
    get_editor_entity_label(world, pin, name, sizeof(name));
    if (info.source) {
        get_editor_entity_label(world, info.source, value, sizeof(value));
    } else {
        nodegraph_variable_value(world, pin, value, sizeof(value));
    }
    snprintf(label, size, "%s%s%s%s%s", name, info.type ? " / " : "", info.type ? info.type : "",
        value[0] ? (info.source ? " <- " : " = ") : "", value);
}

static void nodegraph_pin_caption(ecs* world, entity pin, NodegraphPinInfo info, char* label, uint size) {
    char name[80];
    get_editor_entity_label(world, pin, name, sizeof(name));
    snprintf(label, size, "%s%s%s", name, info.type ? " / " : "", info.type ? info.type : "");
}

static byte nodegraph_edit_value(ecs* world, entity target, const char* text) {
    if (!zox_valid(target) || (zox_has(target, NodeInput) && !nodegraph_pin_info(world, target).editable) ||
        !nodegraph_variable_parse(world, target, text)) {
        return 0;
    }
    node_graph_edited(world, target);
    return 1;
}

static void nodegraph_view_socket(ecs* world, entity list, int2 at, color tint) {
    const int2 size = int2_single(10);
    const entity socket = spawn_uic(world, prefab_element_frame, list, float2_half, at, size, size, tint, tint);
    zox_setv(socket, FrameCorner, 2);
    zox_setv(socket, OutlineThickness, 1);
    nodegraph_view_layer(world, list, socket, 5);
}

static entity spawn_nodegraph_view_pin(ecs* world, entity list, entity pin, int2 position, int2 size, byte chosen) {
    char role[224];
    const NodegraphPinInfo info = nodegraph_pin_info(world, pin);
    nodegraph_pin_label(world, pin, info, role, sizeof(role));
    const color outline = chosen ? color_white : info.tint;
    const entity e = spawn_nodegraph_view_button(world, list, role, position, size, nodegraph_pin_font, outline, pin, 4);
    zox_setv(e, ClickEvent, ((ClickEvent) { &button_event_nodegraph_pin }).value);
    if (zox_has(pin, NodeInput)) {
        zox_add(e, ClickOnPress);
    }
    return e;
}

// a pin's or a variable's place, for the wires to it
typedef struct {
    entity e;
    int2 position;
} NodegraphViewPlace;

static int2 nodegraph_view_find(const NodegraphViewPlace* places, int count, entity e, byte* found) {
    for (int i = 0; i < count; i++) {
        if (places[i].e == e) {
            *found = 1;
            return places[i].position;
        }
    }
    *found = 0;
    return int2_zero;
}

// whether node is linked into graph's execution (a start or after one), not just created in it
static byte nodegraph_view_linked(ecs* world, entity graph, entity node) {
    const entity parent = zox_get_parent(world, node);
    if (parent != graph) {
        return zox_valid(parent) && zox_has(parent, Node);
    }
    for (int i = 0; ; i++) {
        const entity start = zox_get_link_index(world, graph, NodeLink, i);
        if (!start || start == node) {
            return start == node;
        }
    }
}

static void nodegraph_step_label(ecs* world, entity node, char* label, uint size) {
    if (zox_has(node, ZoxName)) {
        get_editor_entity_label(world, node, label, size);
        return;
    }
    const struct { entity tag; const char* name; } kinds[] = {
        { zox_id(FillNode), "fill" }, { zox_id(FillShape2Node), "fill shape" },
        { zox_id(NoiseNode), "noise" }, { zox_id(VaryNode), "vary" },
        { zox_id(BevelNode), "bevel" }, { zox_id(OutlineNode), "outline" },
        { zox_id(WaterNode), "water" }, { zox_id(TextureOutputNode), "output" },
    };
    for (uint i = 0; i < sizeof(kinds) / sizeof(*kinds); i++) {
        if (zox_has_id(node, kinds[i].tag)) {
            snprintf(label, size, "%s", kinds[i].name);
            return;
        }
    }
    get_editor_entity_label(world, node, label, size);
}

// fills the window's pan view with the graph: its nodes and their pins, links, wires and variables, its created nodes
//  not linked yet in a column before the starts
typedef struct {
    int columns, rows, bands, below, wire_space;
    int2 stride, panel, pin, variables, result;
    int left, right;
} NodegraphViewLayout;

static int nodegraph_label_width(const char* label, int font) {
    return calculate_zext_size((const byte*) label, strlen(label), font, (byte2) { 4, 2 }, default_line_padding).x + 12;
}

typedef struct { int count, width; } NodegraphPropertyMeasure;

static void nodegraph_measure_property(const char* label, void* context) {
    NodegraphPropertyMeasure* measure = context;
    measure->count++;
    measure->width = int_max(measure->width, nodegraph_label_width(label, nodegraph_pin_font));
}

static NodegraphViewLayout nodegraph_view_measure(ecs* world, NodegraphViewNode_array_d* nodes,
    const entity_array_d* variables, int preview_room)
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
        node->width = int_max(node->width, measure.width + 16);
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
                    width += nodegraph_label_width(label, nodegraph_pin_font);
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
        rows = int_max(rows, pins + measure.count + (measure.count > 0));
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
    layout.result = (int2) { nodegraph_label_width("Final result", nodegraph_view_font), layout.panel.y };
    layout.right = edge + clearance + layout.result.x / 2;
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

static void nodegraph_view_collect_loose(ecs* world, entity graph, NodegraphViewNode_array_d* nodes) {
    if (zox_has(graph, NodeGraph)) {
        entity_array_d* loose = zox_children_collect(world, graph, zox_id(Node));
        for (size_t i = 0; i < loose->size; i++) {
            nodegraph_view_add(nodes, loose->data[i], 0);
        }
        dispose_entity_array_d(loose);
    }
}

static int2 nodegraph_view_capture_size(ecs* world, entity graph, int preview_room) {
    NodegraphViewNode_array_d* nodes = nodegraph_view_collect(world, graph);
    nodegraph_view_collect_loose(world, graph, nodes);
    entity_array_d* variables = zox_children_collect(world, graph, zox_id(NodeVariable));
    const NodegraphViewLayout layout = nodegraph_view_measure(world, nodes, variables, preview_room);
    char title[80];
    get_editor_entity_label(world, graph, title, sizeof(title));
    const int top = (layout.bands - 1) * layout.rows * layout.stride.y / 2;
    const int high = int_max(146, int_max(top + 120, (int) variables->size * 36 + 32) + 16);
    const int low = -int_max(top + (layout.rows - 1) * layout.stride.y + layout.below + 40 + layout.wire_space,
        (int) variables->size * 36);
    const int2 size = {
        int_max(layout.right - layout.left + layout.variables.x / 2 + layout.result.x / 2 + 80,
            nodegraph_label_width(title, 18) + 440),
        high - low + 110
    };
    dispose_entity_array_d(variables);
    dispose_NodegraphViewNode_array_d(nodes);
    return size;
}
zoxel_dynamic_array(NodegraphViewPlace)

static void nodegraph_view_line(ecs* world, entity list, const int2* points, int count, color tint, byte layer) {
    for (int i = 1; i < count; i++) {
        if (!int2_equals(points[i - 1], points[i])) {
            spawn_ui_line2(world, list, points[i - 1], points[i], float2_half, float2_half, tint, 2, 0,
                float2_zero, int2_zero, layer);
        }
    }
}

static void nodegraph_execution_route(NodegraphViewLayout layout, NodegraphViewNode from, NodegraphViewNode to, int2* points) {
    const int2 a = nodegraph_layout_place(layout, from), b = nodegraph_layout_place(layout, to);
    const int2 start = { a.x + from.width / 2, a.y };
    const int2 end = { b.x - to.width / 2, b.y };
    const int gutter = start.x + 18 + layout.wire_space;
    const byte adjacent = to.column == from.column + 1 &&
        from.column / nodegraph_view_wrap == to.column / nodegraph_view_wrap;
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

typedef struct {
    ecs* world;
    entity list;
    int2 at;
    int width;
} NodegraphPropertyDraw;

static void nodegraph_draw_property(const char* label, void* context) {
    NodegraphPropertyDraw* draw = context;
    ecs* world = draw->world;
    const entity text = spawn_text(world, prefab_text, draw->list, draw->at, float2_half, nodegraph_pin_font,
        zox_alignment_centre, byte2_single(2), label, (color) { 181, 191, 211, 255 }, color_black);
    nodegraph_view_layer(world, draw->list, text, 4);
    zox_add(text, TextFit);
    zox_setv(text, TextFitFontSize, nodegraph_pin_font);
    zox_setv(text, TextFitWidth, draw->width);
    draw->at.y -= nodegraph_pin_step;
}

static byte nodegraph_snapshot_visible(const TextureData* pixels) {
    for (size_t i = 0; pixels && i < pixels->length; i++) {
        if (pixels->value[i].a) {
            return 1;
        }
    }
    return 0;
}

void fill_nodegraph_view(ecs* world, entity list, entity root) {
    const entity window = zox_get_parent_by_id(world, list, zox_id(NodegraphUI));
    const byte capture = window && zox_has(window, NodegraphCapture);
    NodegraphViewNode_array_d* nodes = nodegraph_view_collect(world, root);
    const size_t linked = nodes->size;
    entity_array_d* variables = zox_children_collect(world, root, zox_id(NodeVariable));
    nodegraph_view_collect_loose(world, root, nodes);
    const entity source = window ? zox_get_link(world, window, NodegraphSourceLink) : 0;
    const entity preview = window ? zox_get_link(world, window, NodegraphPreviewLink) : 0;
    const entity selected_node = window ? zox_get_link(world, window, NodegraphSelectedLink) : 0;
    const byte steps_shown = window && !zox_has(window, NodegraphStepsHidden);
    const int preview_room = steps_shown && preview ? nodegraph_view_icon * (1 + (selected_node != 0)) : 0;
    const NodegraphViewLayout layout = nodegraph_view_measure(world, nodes, variables, preview_room);
    const entity canvas = zox_get_parent_by_id(world, list, zox_id(Canvas));
    NodegraphViewPlace_array_d* pins = create_NodegraphViewPlace_array_d(initial_dynamic_array_size);
    const byte layer = zox_getv(list, Layer) + 3;
    char label[256];
    if (capture) {
        char name[80];
        get_editor_entity_label(world, root, name, sizeof(name));
        snprintf(label, sizeof(label), "%s  /  seed %lld", name, (long long) zox_getv(window, NodegraphPreviewSeed));
        const int2 at = { (layout.left + layout.right) / 2,
            int_max((layout.bands - 1) * layout.rows * layout.stride.y / 2 + 120,
                (int) variables->size * 36 + 32) };
        spawn_nodegraph_view_button(world, list, label, at, (int2) { nodegraph_label_width(label, 18), 32 },
            18, editor_button_outline, root, 4);
    }
    for (size_t i = 0; i < nodes->size; i++) {
        const NodegraphViewNode node = nodes->data[i];
        const int2 center = i >= linked && !capture && zox_has(node.node, NodegraphPlace) ?
            zox_getv(node.node, NodegraphPlace) : nodegraph_layout_place(layout, node);
        const entity snapshot = steps_shown ? find_node_snapshot(world, preview, node.node) : 0;
        const entity icon = snapshot ? zox_get_link(world, snapshot, TextureLink) : 0;
        const TextureData* pixels = icon ? zox_get(icon, TextureData) : NULL;
        const byte selected = node.node == selected_node;
        const int size = nodegraph_snapshot_visible(pixels) ? nodegraph_view_icon * (1 + selected) : 0;
        nodegraph_step_label(world, node.node, label, sizeof(label));
        const int2 title = { center.x, center.y + nodegraph_title_offset };
        spawn_nodegraph_view_button(world, list, label, title, (int2) { node.width, layout.panel.y }, nodegraph_view_font,
            editor_button_outline, node.node, 4);
        const color execution = { 210, 221, 239, 255 };
        nodegraph_view_socket(world, list, (int2) { center.x - node.width / 2, center.y }, execution);
        nodegraph_view_socket(world, list, (int2) { center.x + node.width / 2, center.y }, execution);
        int pin_rows = 0;
        for (int side = 0; side < 2; side++) {
            entity_array_d* children = zox_children_collect(world, node.node, side ? zox_id(NodeOutput) : zox_id(NodeInput));
            pin_rows = int_max(pin_rows, children->size);
            for (size_t p = 0; p < children->size; p++) {
                // Execution uses the panel's center line. Data pins sit below it in their own lanes.
                const int direction = side ? 1 : -1;
                const int2 pin_size = { node.pin_width[side], layout.pin.y };
                const int2 at = { center.x + direction * ((node.width - pin_size.x) / 2 - 8),
                    center.y - nodegraph_pin_step * ((int) p + 1) };
                const entity pin = children->data[p];
                const NodegraphPinInfo info = nodegraph_pin_info(world, pin);
                if (info.editable) {
                    nodegraph_pin_caption(world, pin, info, label, sizeof(label));
                    const int caption = nodegraph_label_width(label, nodegraph_pin_font);
                    const int left = at.x - pin_size.x / 2;
                    const entity button = spawn_nodegraph_view_button(world, list, label,
                        (int2) { left + caption / 2, at.y }, (int2) { caption, pin_size.y },
                        nodegraph_pin_font, info.tint, pin, 4);
                    zox_setv(button, ClickEvent, &button_event_nodegraph_pin);
                    zox_add(button, ClickOnPress);
                    nodegraph_variable_value(world, pin, label, sizeof(label));
                    const int field = pin_size.x - caption - 4;
                    nodegraph_spawn_value_field(world, list, pin, label, (int2) { left + caption + 4 + field / 2, at.y },
                        (int2) { field, pin_size.y }, nodegraph_pin_font);
                } else {
                    spawn_nodegraph_view_pin(world, list, pin, at, pin_size, pin == source);
                }
                const int2 socket = nodegraph_pin_socket(node, center, side, p);
                nodegraph_view_socket(world, list, socket, info.tint);
                NodegraphViewPlace_array_d_add(pins, ((NodegraphViewPlace) { pin, socket }));
            }
            dispose_entity_array_d(children);
        }
        NodegraphPropertyDraw properties = { world, list,
            { center.x, center.y - (pin_rows + 1) * nodegraph_pin_step },
            node.width - 16 };
        NodegraphPropertyMeasure measure = { 0 };
        model_nodegraph_property_rows(world, node.node, nodegraph_measure_property, &measure);
        if (measure.count) {
            nodegraph_draw_property("Properties", &properties);
            model_nodegraph_property_rows(world, node.node, nodegraph_draw_property, &properties);
        }
        int below = center.y - properties.at.y - nodegraph_pin_step / 2;
        if (size) {
            const int2 at = { center.x, center.y - below - size / 2 - 6 };
            const entity image = spawn_image(world, prefab_element, list, canvas, at, int2_single(size), float2_half,
                layer + 1 + selected * 2, 0, icon);
            nodegraph_view_layer(world, list, image, 4 + selected * 2);
            zox_add(image, NodegraphStepIcon);
            below += size + 12;
        }
        const int upper = nodegraph_title_offset + layout.panel.y / 2;
        const int2 card_at = { center.x, center.y + (upper - below) / 2 };
        const int2 card_size = { node.width, upper + below };
        const entity card = spawn_uic(world, prefab_element_frame, list, float2_half, card_at, card_size, card_size,
            (color) { 25, 31, 42, 255 }, (color) { 56, 66, 83, 255 });
        zox_add(card, NodegraphCard);
        zox_setv(card, FrameCorner, 5);
        zox_setv(card, OutlineThickness, 2);
        nodegraph_view_layer(world, list, card, 1);
    }
    for (size_t i = 0; i < linked; i++) {
        const NodegraphViewNode node = nodes->data[i];
        zox_each_link(world, node.node, NodeLink, next) {
            for (size_t j = 0; j < linked; j++) {
                if (nodes->data[j].node == next) {
                    int2 points[6];
                    nodegraph_execution_route(layout, node, nodes->data[j], points);
                    const color tint = zox_has(next, NodeTrue) ? color_green : zox_has(next, NodeFalse) ? color_red :
                        (color) { 155, 174, 206, 255 };
                    nodegraph_view_line(world, list, points, 6, tint, layer);
                    break;
                }
            }
        }
    }
    for (size_t i = 0; i < variables->size; i++) {
        const entity variable = variables->data[i];
        nodegraph_variable_label(world, variable, label, sizeof(label));
        const int2 at = { layout.left, ((int) variables->size - 1) * 36 - (int) i * 72 };
        const entity panel = spawn_nodegraph_view_button(world, list, label, at, layout.variables, nodegraph_view_font,
            variable == source ? color_white : (color) { 170, 150, 60, 255 }, variable, 4);
        zox_setv(panel, ClickEvent, ((ClickEvent) { &button_event_nodegraph_variable }).value);
        const int2 socket = { at.x + layout.variables.x / 2, at.y };
        NodegraphPinInfo info = nodegraph_pin_info(world, variable);
        for (size_t p = 0; !info.type && p < pins->size; p++) {
            const entity pin = pins->data[p].e;
            if (zox_has(pin, NodeInput) && zox_get_link(world, pin, VariableLink) == variable) {
                info = nodegraph_pin_info(world, pin);
            }
        }
        nodegraph_view_socket(world, list, socket, info.tint);
        NodegraphViewPlace_array_d_add(pins, ((NodegraphViewPlace) { variable, socket }));
        nodegraph_variable_value(world, variable, label, sizeof(label));
        if (variable == source && label[0]) {
            nodegraph_spawn_value_field(world, list, variable, label, (int2) { at.x, at.y - layout.panel.y - 6 },
                layout.variables, nodegraph_view_font);
        }
    }
    const entity result = preview ? zox_get_link(world, preview, TextureLink) : 0;
    const TextureData* result_pixels = result ? zox_get(result, TextureData) : NULL;
    if (result_pixels && result_pixels->length && linked) {
        size_t output = 0;
        for (size_t i = 1; i < linked; i++) {
            if (nodes->data[i].column >= nodes->data[output].column) {
                output = i;
            }
        }
        const GraphStack* stack = zox_get(root, GraphStack);
        if (stack && stack->count) {
            const size_t last = nodegraph_view_index(nodes, stack->steps[stack->count - 1].node);
            if (last < linked) {
                output = last;
            }
        }
        const NodegraphViewNode node = nodes->data[output];
        const int2 from = nodegraph_layout_place(layout, node);
        const int2 at = { layout.right, from.y };
        const int2 start = { from.x + node.width / 2, from.y };
        const int2 end = { at.x - layout.result.x / 2, at.y };
        const color tint = { 155, 174, 206, 255 };
        if (node.column % nodegraph_view_wrap == int_min(layout.columns, nodegraph_view_wrap) - 1) {
            const int2 points[] = { start, end };
            nodegraph_view_line(world, list, points, 2, tint, layer);
        } else {
            const int gutter = start.x + 18;
            const int lane = from.y - (layout.rows - 1 - node.row) * layout.stride.y - layout.below - 24;
            const int2 points[] = { start, { gutter, from.y }, { gutter, lane },
                { end.x - 16, lane }, { end.x - 16, end.y }, end };
            nodegraph_view_line(world, list, points, 6, tint, layer);
        }
        nodegraph_view_socket(world, list, end, tint);
        spawn_nodegraph_view_button(world, list, "Final result", at, layout.result, nodegraph_view_font,
            editor_button_outline, root, 4);
        spawn_image(world, prefab_element, list, canvas, int2_add(at, (int2) { 0, 82 }), int2_single(128),
            float2_half, layer + 1, 0, result);
    }
    int wire = 0;
    for (size_t i = 0; i < pins->size; i++) {
        const NodegraphViewPlace pin = pins->data[i];
        const entity wired = zox_has(pin.e, NodeInput) ? zox_get_link(world, pin.e, VariableLink) : 0;
        byte found;
        const int2 from = nodegraph_view_find(pins->data, pins->size, wired, &found);
        if (wired && found) {
            const color tint = nodegraph_pin_info(world, pin.e).tint;
            const int offset = 10 + wire++ * 3;
            const int incoming = pin.position.x - offset;
            const int outgoing = from.x + offset;
            const entity from_node = zox_get_parent(world, wired);
            const entity to_node = zox_get_parent(world, pin.e);
            int first_column = -1, last_column = 0;
            for (size_t j = 0; j < nodes->size; j++) {
                const NodegraphViewNode node = nodes->data[j];
                if (node.node == from_node) first_column = node.column;
                if (node.node == to_node) last_column = node.column;
            }
            const int first_band = first_column < 0 ? -1 : first_column / nodegraph_view_wrap;
            const int last_band = last_column / nodegraph_view_wrap;
            const int top = (layout.bands - 1) * layout.rows * layout.stride.y / 2;
            const int source_lane = top - (int_max(0, first_band) * layout.rows + layout.rows - 1) *
                layout.stride.y - layout.below - 12 - offset;
            const int target_lane = top - (last_band * layout.rows + layout.rows - 1) *
                layout.stride.y - layout.below - 12 - offset;
            const int corridor = layout.left + layout.variables.x / 2 + offset;
            const byte nearby = first_band == last_band && last_column == first_column + 1;
            if (nearby) {
                const int2 points[] = { from, { outgoing, from.y }, { outgoing, pin.position.y }, pin.position };
                nodegraph_view_line(world, list, points, 4, tint, layer);
            } else {
                const int2 points[] = { from, { outgoing, from.y }, { outgoing, source_lane },
                    { corridor, source_lane }, { corridor, target_lane }, { incoming, target_lane },
                    { incoming, pin.position.y }, pin.position };
                nodegraph_view_line(world, list, points, 8, tint, layer);
            }
        }
    }
    dispose_NodegraphViewPlace_array_d(pins);
    dispose_entity_array_d(variables);
    dispose_NodegraphViewNode_array_d(nodes);
}

// zoomed out to fit it all (to half at least), a frame after its panels spawned (their zoom 1 places readable)
void nodegraph_window_fit_delayed(ecs* world, entity window) {
    const entity list = zox_valid(window) ? get_editor_window_list(world, window) : 0;
    if (!list) {
        return;
    }
    int2 low = int2_zero, high = int2_zero;
    iter children = zox_children(world, list);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity child = children.entities[i];
            const LayoutLinePoints* line = zox_get(child, LayoutLinePoints);
            if (line) {
                low = (int2) { int_min(low.x, int_min(line->start.x, line->end.x) - 12),
                    int_min(low.y, int_min(line->start.y, line->end.y) - 12) };
                high = (int2) { int_max(high.x, int_max(line->start.x, line->end.x) + 12),
                    int_max(high.y, int_max(line->start.y, line->end.y) + 12) };
                continue;
            }
            const LayoutPosition* position = zox_get(child, LayoutPosition);
            const LayoutSize* bounds = zox_get(child, LayoutSize);
            if (!position || !bounds) {
                continue;
            }
            const int2 p = position->value;
            const int2 pad = { bounds->value.x / 2 + 12, bounds->value.y / 2 + 12 };
            low = (int2) { int_min(low.x, p.x - pad.x), int_min(low.y, p.y - pad.y) };
            high = (int2) { int_max(high.x, p.x + pad.x), int_max(high.y, p.y + pad.y) };
        }
    }
    const int2 size = zox_getv(list, LayoutSize);
    const int2 extent = { int_max(1, high.x - low.x), int_max(1, high.y - low.y) };
    // no smaller than half: smaller is unreadable, pan to the rest
    const float zoom = fmaxf(0.5f, fminf(1, fminf(size.x / (float) extent.x, size.y / (float) extent.y)));
    pan_view_set_zoom(world, list, zoom);
    // centred on it all (after the zoom: its scroll is set last)
    const int2 middle = { (low.x + high.x) / 2, (low.y + high.y) / 2 };
    zox_setv(list, ListScrollX, (int) roundf(middle.x * zoom));
    zox_setv(list, ListScrollY, (int) roundf(-middle.y * zoom));
    zox_add(list, ListPositionDirty);
}

// its panels a frame on: spawned from a click (a system's, deferred) its list's components can't be read yet, as the
//  inspector's rows (inspector_dirty_delayed)
void nodegraph_window_fill_delayed(ecs* world, entity window) {
    const entity list = zox_valid(window) ? get_editor_window_list(world, window) : 0;
    if (list) {
        if (zox_has(window, NodegraphCapture)) {
            const entity canvas = zox_get_parent_by_id(world, window, zox_id(Canvas));
            const entity bar = zox_get_child_by_id(world, canvas, zox_id(Menubar));
            const entity header = zox_get_child_by_id(world, window, zox_id(Header));
            if (bar) {
                set_children_render_disabled(world, bar, 1);
            }
            if (header) {
                set_children_render_disabled(world, header, 1);
            }
        }
        const entity scrollview = zox_get_link(world, window, ScrollviewLink);
        entity_array_d* bars = zox_children_collect(world, scrollview, zox_id(Scrollbar));
        entity_array_d* horizontal = zox_children_collect(world, scrollview, zox_id(HorizontalScrollbar));
        for (size_t i = 0; i < bars->size; i++) {
            zox_delete(bars->data[i]);
        }
        dispose_entity_array_d(bars);
        for (size_t i = 0; i < horizontal->size; i++) {
            zox_delete(horizontal->data[i]);
        }
        dispose_entity_array_d(horizontal);
        fill_nodegraph_view(world, list, zox_getv(window, Target));
        delay_event(world, &nodegraph_window_fit_delayed, window, 0);
        zox_add(window, Dirty);     // laid out again, its header's icon and buttons there now: its title fits between
    }
}

// its places at its zoom a frame on, once its new panels' zoom 1 places are readable
void nodegraph_window_apply_delayed(ecs* world, entity window) {
    const entity list = zox_valid(window) ? get_editor_window_list(world, window) : 0;
    if (list) {
        pan_view_apply(world, list);
    }
}

// the graph drawn again, its pan and zoom kept
void nodegraph_window_redraw(ecs* world, entity window) {
    const entity list = zox_valid(window) ? get_editor_window_list(world, window) : 0;
    if (!list) {
        return;
    }
    clear_editor_list(world, list);
    fill_nodegraph_view(world, list, zox_getv(window, Target));
    delay_event(world, &nodegraph_window_apply_delayed, window, 0);
}

static void nodegraph_window_redraw_pending(ecs* world, entity window) {
    if (!zox_valid(window) || !zox_getv(window, NodegraphRedraw)) {
        return;
    }
    zox_setm(window, NodegraphRedraw, 0);
    nodegraph_window_redraw(world, window);
}

// redrawn a frame after an edit, what it made can be read then; once for a frame's requests (two redraws in a frame
//  both cleared the list before the first's panels landed: each twice, a click on one lost, tst editor_playtest)
void nodegraph_window_refresh(ecs* world, entity window) {
    if (!zox_valid(window) || zox_getv(window, NodegraphRedraw)) {
        return;
    }
    zox_setm(window, NodegraphRedraw, 1);
    delay_event(world, &nodegraph_window_redraw_pending, window, 0);
}

// wires input to source (a graph variable or a node's output); a source node not running yet goes in just before the
//  node it feeds, so it has made its output when that one begins
void nodegraph_wire(ecs* world, entity input, entity source) {
    zox_link(world, input, VariableLink, source);
    const entity node = zox_get_parent(world, input);
    node_graph_edited(world, node);
    const entity from = zox_has(source, NodeOutput) ? zox_get_parent(world, source) : 0;
    const entity graph = from ? zox_get_parent(world, from) : 0;
    if (zox_valid(graph) && zox_has(graph, NodeGraph) && !nodegraph_view_linked(world, graph, from)) {
        insert_node_before(world, from, node);
    }
}

// a pin clicked: an input wires to the window's chosen source, an output becomes the source
void button_event_nodegraph_pin(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity pin = zox_getv(event.clicked, Target);
    if (!window || !zox_valid(pin)) {
        return;
    }
    const entity source = zox_get_link(world, window, NodegraphSourceLink);
    if (zox_has(pin, NodeInput) && zox_valid(source)) {
        nodegraph_wire(world, pin, source);
        zox_unlink(world, window, NodegraphSourceLink, source);
        nodegraph_window_preview(world, window, zox_getv(window, Target), zox_getv(window, NodegraphPreviewSeed));
    } else if (zox_has(pin, NodeOutput)) {
        zox_set_link(world, window, NodegraphSourceLink, pin);
    }
    nodegraph_window_refresh(world, window);
}

// a variable clicked: inspected, and the source for the next input clicked
void button_event_nodegraph_variable(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity variable = zox_getv(event.clicked, Target);
    inspector_select_target(world, event.clicker, variable);
    if (window) {
        zox_set_link(world, window, NodegraphSourceLink, variable);
        nodegraph_window_refresh(world, window);
    }
}

// the menu's actions past the kinds of node (NodegraphMenuKind)
#define nodegraph_menu_delete 250       // its Target, a node or a variable
#define nodegraph_menu_seed 251         // the preview's next seed
#define nodegraph_menu_steps 252        // the steps' icons folded away, or back
#define nodegraph_menu_save 253         // the graph saved to its file (nodegraph_file)
#define nodegraph_menu_open 254         // its file loaded, the window showing it

entity spawn_nodegraph_window(ecs* world, entity canvas, entity graph);

// a loaded graph shown in a new window a frame on (loaded in a click, it's whole on the merge), owned by it: closing
//  the window lets it go
void nodegraph_open_loaded_delayed(ecs* world, entity graph) {
    const entity canvas = get_editor_canvas(world);
    const entity window = canvas && zox_valid(graph) ? spawn_nodegraph_window(world, canvas, graph) : 0;
    if (window) {
        zox_set_parent_non_fragment(world, graph, window);
    }
}

// a graph's file: res/graphs/<its name>.graph (graphs are data, beside the game's other resources); a new string
char* nodegraph_file(ecs* world, entity graph) {
    char* folder = join_paths(resources_path, "graphs");
    create_new_directory(folder);
    char name[96];
    get_editor_entity_label(world, graph, name, sizeof(name) - 6);
    strcat(name, ".graph");
    char* path = join_paths(folder, name);
    free(folder);
    return path;
}

// a menu item: create a variable (a box's size, 8 a side) or a registered kind's node (in the graph, not linked yet),
//  delete what was clicked on, the preview's next seed, or fold its steps away
void button_event_nodegraph_create(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity graph = window ? zox_getv(window, Target) : 0;
    if (!zox_valid(graph) || !zox_has(graph, NodeGraph)) {
        return;
    }
    const byte kind = zox_getv(event.clicked, NodegraphMenuKind);
    if (kind == nodegraph_menu_steps) {
        if (zox_has(window, NodegraphStepsHidden)) {
            zox_remove(window, NodegraphStepsHidden);
        } else {
            zox_add(window, NodegraphStepsHidden);
        }
        nodegraph_window_refresh(world, window);
        return;
    }
    if (kind == nodegraph_menu_save || kind == nodegraph_menu_open) {
        char* path = nodegraph_file(world, graph);
        if (kind == nodegraph_menu_save) {
            save_nodegraph(world, graph, path);
            nodegraph_window_refresh(world, window);
        } else {
            const entity loaded = load_nodegraph(world, 0, path);
            if (loaded) {
                delay_event(world, &nodegraph_open_loaded_delayed, loaded, 0);
            }
        }
        free(path);
        return;
    }
    lint seed = zox_getv(window, NodegraphPreviewSeed);
    if (kind == nodegraph_menu_seed) {
        zox_setv(window, NodegraphPreviewSeed, ++seed);
    } else if (kind == nodegraph_menu_delete) {
        const entity victim = zox_getv(event.clicked, Target);
        if (zox_has(victim, Node)) {
            remove_node(world, victim);
        } else if (zox_has(victim, NodeVariable)) {
            zox_delete(victim);
        }
    } else if (!kind) {
        entity variables[64];
        char name[32];
        snprintf(name, sizeof(name), "variable %u",
            zox_get_children_by_id(world, graph, variables, 64, zox_id(NodeVariable)) + 1);
        const entity variable = spawn_node_variable(world, graph, name);
        zox_setv(variable, Byte3Value, byte3_single(8));
    } else if (kind <= node_kinds_count) {
        // at the right click: the menu's first item's place, half a panel left of it
        const entity node = node_kinds[kind - 1].spawn(world);
        zox_set_parent_non_fragment(world, node, graph);
        if (!zox_get_link(world, graph, NodeLink)) {
            new_link_single_node(world, graph, node);   // a new graph's first node: where it starts
        }
        if (zox_has(event.clicked, NodegraphPlace)) {
            zox_setv(node, NodegraphPlace, zox_getv(event.clicked, NodegraphPlace));
        }
    }
    nodegraph_window_preview(world, window, graph, seed);
    nodegraph_window_refresh(world, window);
}

// the node or variable whose panel is at (zoom 1), 0 if none
static entity nodegraph_view_at(ecs* world, entity list, int2 at) {
    iter children = zox_children(world, list);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity child = children.entities[i];
            const entity target = zox_has(child, Target) ? zox_getv(child, Target) : 0;
            const PanBase* base = zox_get(child, PanBase);
            if (!base || !zox_valid(target) || !(zox_has(target, Node) || zox_has(target, NodeVariable)) ||
                zox_has(child, NodegraphValueField)) {
                continue;
            }
            const int4 box = base->value;
            if (abs(at.x - box.x) <= box.z / 2 && abs(at.y - box.y) <= box.w / 2) {
                zox_children_end(children);
                return target;
            }
        }
    }
    return 0;
}

// a menu item, index items from the pointer: down, or up when the pointer's in the view's lower half (it stays inside)
static entity spawn_nodegraph_menu_item(ecs* world, entity list, const char* label, int2 at, int index, byte up,
    byte kind, entity target)
{
    // readable at any zoom: its size fixed, its offsets from the pointer at the view's zoom (PanFixedSize)
    const float zoom = zox_getv(list, ListZoom);
    const int step = (nodegraph_view_panel.y + 2) * (up ? 1 : -1);
    const int2 position = { at.x + (int) (nodegraph_view_panel.x / 2 / zoom), at.y + (int) ((index + up) * step / zoom) };
    // over the panels it opens on
    const entity item = spawn_nodegraph_view_button(world, list, label, position, nodegraph_view_panel,
        nodegraph_view_font, color_white, target, 6);
    zox_add(item, PanFixedSize);
    zox_setv(item, NodegraphPlace, at);     // where a node it makes goes
    zox_setv(item, NodegraphMenuKind, kind);
    zox_setv(item, ClickEvent, ((ClickEvent) { &button_event_nodegraph_create }).value);
    return item;
}

// a right click on the view (eve/_.c, its RightClick): its menu there; on a node or a variable, delete it; else create a
//  variable or each registered kind of node; with a preview, its next seed and its steps folded
void nodegraph_view_menu(ecs* world, entity list, entity player, int2 at) {
    (void) player;
    const entity window = zox_get_parent_by_id(world, list, zox_id(NodegraphUI));
    const entity graph = window ? zox_getv(window, Target) : 0;
    if (!zox_valid(graph) || !zox_has(graph, NodeGraph)) {
        return;
    }
    const entity under = nodegraph_view_at(world, list, at);
    nodegraph_window_redraw(world, window);     // an open menu closes, then this one
    char label[80];
    int index = 0;
    const byte up = at.y * zox_getv(list, ListZoom) + zox_getv(list, ListScrollY) < 0;    // below the view's middle
    if (under) {
        char name[64];
        get_editor_entity_label(world, under, name, sizeof(name));
        snprintf(label, sizeof(label), "delete %s", name);
        spawn_nodegraph_menu_item(world, list, label, at, index++, up, nodegraph_menu_delete, under);
        return;
    }
    for (byte kind = 0; kind <= node_kinds_count; kind++) {
        snprintf(label, sizeof(label), "+ %s", kind ? node_kinds[kind - 1].name : "variable");
        spawn_nodegraph_menu_item(world, list, label, at, index++, up, kind, graph);
    }
    spawn_nodegraph_menu_item(world, list, "save graph", at, index++, up, nodegraph_menu_save, graph);
    spawn_nodegraph_menu_item(world, list, "open saved", at, index++, up, nodegraph_menu_open, graph);
    if (zox_get_link(world, window, NodegraphPreviewLink)) {
        spawn_nodegraph_menu_item(world, list, "next seed", at, index++, up, nodegraph_menu_seed, graph);
        spawn_nodegraph_menu_item(world, list, zox_has(window, NodegraphStepsHidden) ? "show steps" : "hide steps", at,
            index++, up, nodegraph_menu_steps, graph);
    }
}

// a variable's value typed in and Enter pressed: set, its graph run again
void nodegraph_value_submit_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity field = it->entities[i];
        zox_remove(field, TextInputSubmitted);
        const entity window = zox_get_parent_by_id(world, field, zox_id(NodegraphUI));
        char* text = input_field_value(world, field);
        if (window && nodegraph_edit_value(world, zox_getv(field, Target), text)) {
            nodegraph_window_preview(world, window, zox_getv(window, Target), zox_getv(window, NodegraphPreviewSeed));
            nodegraph_window_refresh(world, window);
        }
        free(text);
    }
}

// redrawn with its preview once it's run (its stack done) and its icons are baked (polled while the window's open)
void nodegraph_preview_wait(ecs* world, entity window) {
    const entity preview = zox_valid(window) ? zox_get_link(world, window, NodegraphPreviewLink) : 0;
    if (!zox_valid(preview)) {
        return;
    }
    entity_array_d* snapshots = zox_children_collect(world, preview, zox_id(NodeSnapshot));
    byte baked = snapshots->size && !zox_has(preview, Generating);
    for (size_t i = 0; i < snapshots->size && baked; i++) {
        const entity icon = zox_get_link(world, snapshots->data[i], TextureLink);
        baked = zox_valid(icon) && zox_get(icon, TextureData)->length;
    }
    dispose_entity_array_d(snapshots);
    if (baked) {
        const entity graph = zox_getv(window, Target);
        const GraphStack* stack = zox_get(graph, GraphStack);
        if (stack && stack->count) {
            const entity last = find_node_snapshot(world, preview, stack->steps[stack->count - 1].node);
            const entity icon = zox_get_link(world, last, TextureLink);
            if (icon) {
                zox_set_link(world, preview, TextureLink, icon);
            }
        }
        nodegraph_window_refresh(world, window);
    } else {
        delay_event(world, &nodegraph_preview_wait, window, 0.1);
    }
}

// its graph run again for a preview from seed if a module runs it (models: its model graphs), drawn once its steps
//  are: on opening, and after an edit (seed passed, not read back: set in a click it lands on the merge)
void nodegraph_window_preview(ecs* world, entity window, entity graph, lint seed) {
    const entity old = zox_get_link(world, window, NodegraphPreviewLink);
    if (zox_valid(old)) {
        zox_delete(old);
    }
    const entity preview = node_preview_spawn(world, graph, window, seed);
    if (preview) {
        zox_link(world, window, NodegraphPreviewLink, preview);
        delay_event(world, &nodegraph_preview_wait, window, 0.1);
    }
}

// the canvas's nodegraph window, 0 if none
entity get_canvas_nodegraph_window(ecs* world, entity canvas) {
    const entity window = zox_get_child_by_id(world, canvas, zox_id(NodegraphUI));
    return zox_valid(window) ? window : 0;
}

// a window over the game view showing graph (any graph, or a node in one), the canvas's last one replaced
static entity spawn_nodegraph_window_mode(ecs* world, entity canvas, entity graph, entity preview, lint seed, byte capture) {
    const entity root = get_nodegraph_root(world, graph);
    if (!root) {
        return 0;
    }
    const entity old = get_canvas_nodegraph_window(world, canvas);
    if (old) {
        zox_delete(old);
    }
    const int2 canvas_size = zox_getv(canvas, LayoutSize);
    char title[96];
    char name[64];
    get_editor_entity_label(world, root, name, sizeof(name));
    snprintf(title, sizeof(title), "Nodegraph %s", name);
    const entity4 e4 = spawn_editor_window(world, prefab_nodegraph_window, canvas, title, float2_half,
        capture ? int2_subtract(canvas_size, int2_single(16)) :
            (int2) { canvas_size.x * 3 / 5, canvas_size.y * 3 / 5 }, nodegraph_view_font, editor_icon_nodegraph);
    zox_remove(e4.x, Docked);   // over the game view, not a side's dock (a tab once docks stack)
    zox_setv(e4.x, Target, root);
    zox_setv(e4.x, NodegraphPreviewSeed, seed);
    make_list_pannable(world, e4.w);
    zox_add(e4.w, NodegraphView);
    if (capture) {
        zox_add(e4.x, NodegraphCapture);
        if (preview) {
            zox_link(world, e4.x, NodegraphPreviewLink, preview);
            zox_set_parent_non_fragment(world, preview, e4.x);
        }
    } else {
        nodegraph_window_preview(world, e4.x, root, seed);
    }
    delay_event(world, &nodegraph_window_fill_delayed, e4.x, 0);
    return e4.x;
}

entity spawn_nodegraph_window_preview(ecs* world, entity canvas, entity graph, entity preview, lint seed) {
    return spawn_nodegraph_window_mode(world, canvas, graph, preview, seed, preview != 0);
}

entity spawn_nodegraph_window(ecs* world, entity canvas, entity graph) {
    return spawn_nodegraph_window_preview(world, canvas, graph, 0, 666);
}

// opens on the clicked row's canvas (a player's CanvasLink can be another, i.e. a module build's fixture canvas)
void button_event_open_nodegraph(ecs* world, ClickEventData event) {
    const entity canvas = zox_get_parent_by_id(world, event.clicked, zox_id(Canvas));
    if (zox_valid(canvas) && zox_has(event.clicked, Target)) {
        spawn_nodegraph_window(world, canvas, zox_getv(event.clicked, Target));
    }
}
