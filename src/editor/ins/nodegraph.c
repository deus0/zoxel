// The nodegraph window: a graph's nodes as panels and its links as lines, in a pan view (ui fun/pan.c: right drag
//  pans, the wheel zooms), its variables down the left
//  - opened from the inspector's "open graph" row on a nodegraph or a node in one (get_nodegraph_root)
//  - laid out from the graph's starts: a column a step along, each node once, in the column it's first reached,
//    wrapping into bands past 8 columns
//  - a panel's click inspects its node; a link to a NodeTrue node is green, to a NodeFalse red
//  - pins on its panels' edges (inputs left, outputs right) and wires to them: click an output or a variable, then an
//    input, to wire it (a created node goes in just before the node it feeds)
//  - a right click (released without dragging) opens a create menu: a variable, or a kind of node a module registered
//    (add_graph_node_kind); new and moved nodes retain their authored NodegraphPlace
//  - a model graph's preview (node_preview_spawn): run on a model of its own, each node's step an icon beneath it, the
//    clicked node's bigger; its menu has its next seed and folds the icons away
//  - a right click on a node or variable: delete it; a variable clicked: its value to type in under it (Enter sets it)
//  - its menu saves the graph to res/graphs/<name>.graph (nodes/fun/save.c) and opens the saved one
#define nodegraph_view_max 128
#define nodegraph_view_panel ((int2) { 120, 28 })
#define nodegraph_view_font 16
#define nodegraph_view_icon 80
#define nodegraph_result_icon 160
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
    byte properties_open;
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
void nodegraph_window_preview(ecs* world, entity window, entity graph, lint seed);

static byte nodegraph_entry_chain_valid(ecs* world, entity first) {
    entity nodes[node_stack_max];
    int count = 0;
    for (entity node = first; node; node = zox_get_link(world, node, NodeLink)) {
        if (count == node_stack_max || !zox_valid(node) || !zox_has(node, Node) ||
            zox_get_links_count(world, node, NodeLink) > 1) {
            return 0;
        }
        for (int i = 0; i < count; i++) {
            if (nodes[i] == node) {
                return 0;
            }
        }
        entity_array_d* inputs = zox_children_collect(world, node, zox_id(NodeInput));
        byte valid = 1;
        for (size_t i = 0; i < inputs->size && valid; i++) {
            const entity source = zox_get_link(world, inputs->data[i], VariableLink);
            if (source && zox_has(source, NodeOutput)) {
                const entity owner = zox_get_parent(world, source);
                int j = 0;
                while (j < count && nodes[j] != owner) {
                    j++;
                }
                valid = j < count;
            }
        }
        dispose_entity_array_d(inputs);
        if (!valid) {
            return 0;
        }
        nodes[count++] = node;
    }
    return 1;
}

static byte nodegraph_change_entry(ecs* world, entity graph, entity node) {
    if (!zox_valid(graph) || !zox_valid(node) || !zox_has(graph, NodeGraph) || !zox_has(node, Node) ||
        get_nodegraph_root(world, node) != graph) {
        return 0;
    }
    const int count = zox_get_links_count(world, graph, NodeLink);
    for (int i = 0; i < count; i++) {
        if (zox_get_link_index(world, graph, NodeLink, i) == node) {
            zox_unlink(world, graph, NodeLink, node);
            node_graph_edited(world, graph);
            return 1;
        }
    }
    const byte stacked = zox_has(graph, NodeGraphStacked) || zox_has(graph, ModelGraph);
    if (stacked && !nodegraph_entry_chain_valid(world, node)) {
        return 0;
    }
    const entity parent = zox_get_parent(world, node);
    if (parent != graph) {
        zox_unlink(world, parent, NodeLink, node);
    }
    if (stacked) {
        zox_unlink_all(world, graph, NodeLink);
    }
    new_link_single_node(world, graph, node);
    return 1;
}

static void button_event_nodegraph_start(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    if (window) {
        const entity graph = zox_getv(window, Target);
        const entity selected = zox_get_link(world, window, NodegraphSourceLink);
        zox_set_link(world, window, NodegraphSourceLink, selected == graph ? 0 : graph);
        nodegraph_window_refresh(world, window);
    }
}

// a node clicked: inspected, and selected (its step drawn bigger)
void button_event_nodegraph_node(ecs* world, ClickEventData event) {
    if (!zox_has(event.clicked, Target)) {
        return;
    }
    const entity node = zox_getv(event.clicked, Target);
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity graph = window ? zox_getv(window, Target) : 0;
    if (graph && zox_get_link(world, window, NodegraphSourceLink) == graph && zox_has(node, Node)) {
        if (nodegraph_change_entry(world, graph, node)) {
            zox_unlink(world, window, NodegraphSourceLink, graph);
            nodegraph_window_preview(world, window, graph, zox_getv(window, NodegraphPreviewSeed));
            nodegraph_window_refresh(world, window);
        }
        return;
    }
    inspector_select_target(world, event.clicker, node);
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
        const float value = zox_getv(variable, FloatValue);
        nodegraph_format_floats(text, size, &value, 1);
    } else if (zox_has(variable, Int3Value)) {
        const int3 v = zox_getv(variable, Int3Value);
        snprintf(text, size, "%i %i %i", v.x, v.y, v.z);
    } else if (zox_has(variable, Byte3Value)) {
        const byte3 v = zox_getv(variable, Byte3Value);
        snprintf(text, size, "%u %u %u", v.x, v.y, v.z);
    } else if (zox_has(variable, Float3Value)) {
        const float3 v = zox_getv(variable, Float3Value);
        const float values[] = { v.x, v.y, v.z };
        nodegraph_format_floats(text, size, values, 3);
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

// a pin's button on a panel's edge (an input left, an output right): clicked, it wires (button_event_nodegraph_pin)
#define nodegraph_view_pin ((int2) { 76, 22 })
#define nodegraph_pin_font 13
#define nodegraph_pin_step 28
void button_event_nodegraph_pin(ecs* world, ClickEventData event);
void button_event_nodegraph_variable(ecs* world, ClickEventData event);
void button_event_nodegraph_create(ecs* world, ClickEventData event);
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
    const entity parent = zox_has(pin, NodeVariable) ? zox_get_parent(world, pin) : 0;
    if (zox_has(pin, PinTexture) || (asset && zox_has(asset, TextureData)) ||
        (parent && zox_has(parent, TextureGraph) && find_node_variable(world, parent, node_graph_target) == pin)) {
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

static const char* const* nodegraph_value_options(ecs* world, entity target, byte* count) {
    const char* const* options = model_nodegraph_pin_options(world, target, count);
    if (!options && zox_has(target, NodeVariable)) {
        entity_array_d* inputs = zox_each_collect(world, ecs_pair(zox_id(VariableLink), target));
        for (size_t i = 0; !options && i < inputs->size; i++) {
            options = model_nodegraph_pin_options(world, inputs->data[i], count);
        }
        dispose_entity_array_d(inputs);
    }
    return options;
}

static byte nodegraph_edit_value(ecs* world, entity target, const char* text) {
    if (!zox_valid(target) || (zox_has(target, NodeInput) && !nodegraph_pin_info(world, target).editable)) {
        return 0;
    }
    char before[160], after[160];
    nodegraph_variable_value(world, target, before, sizeof(before));
    if (!nodegraph_variable_parse(world, target, text)) {
        return 0;
    }
    nodegraph_variable_value(world, target, after, sizeof(after));
    if (!strcmp(before, after)) {
        return 0;
    }
    node_graph_edited(world, target);
    return 1;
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

static entity spawn_nodegraph_view_pin(ecs* world, entity list, entity pin, int2 position, int2 size, byte chosen) {
    char role[224];
    const NodegraphPinInfo info = nodegraph_pin_info(world, pin);
    nodegraph_pin_label(world, pin, info, role, sizeof(role));
    const byte alignment = zox_has(pin, NodeOutput) ? zox_alignment_right : zox_alignment_left;
    const entity e = spawn_nodegraph_role_button(world, list, role, position, size, nodegraph_pin_font, alignment,
        chosen ? zox_id(PanelHeader) : zox_id(PanelCaption), pin);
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

static byte nodegraph_reaches(ecs* world, entity root, entity node) {
    NodegraphViewNode_array_d* reachable = nodegraph_view_collect(world, root);
    const byte found = nodegraph_view_index(reachable, node) < reachable->size;
    dispose_NodegraphViewNode_array_d(reachable);
    return found;
}

static byte nodegraph_has_stack_room(ecs* world, entity graph) {
    if (!zox_has(graph, ModelGraph) && !zox_has(graph, NodeGraphStacked)) {
        return 1;
    }
    NodegraphViewNode_array_d* nodes = nodegraph_view_collect(world, graph);
    const byte room = nodes->size < node_stack_max;
    dispose_NodegraphViewNode_array_d(nodes);
    return room;
}

static byte nodegraph_change_execution(ecs* world, entity graph, entity from, entity to) {
    if (!zox_valid(from) || !zox_valid(to) || get_nodegraph_root(world, to) != graph ||
        get_nodegraph_root(world, from) != graph || !zox_has(to, Node) || from == to) {
        return 0;
    }
    if (from == graph) {
        return nodegraph_change_entry(world, graph, to);
    }
    if (!zox_has(from, Node) || zox_has(from, ModelEndNode) || zox_has(from, TextureOutputNode)) {
        return 0;
    }
    if (ecs_has_pair(world, from, zox_id(NodeLink), to)) {
        zox_unlink(world, from, NodeLink, to);
        if (zox_get_parent(world, to) == from) {
            zox_set_parent_non_fragment(world, to, graph);
        }
        node_graph_edited(world, graph);
        return 1;
    }
    if (nodegraph_reaches(world, to, from) || zox_get_parent(world, to) != graph ||
        ecs_has_pair(world, graph, zox_id(NodeLink), to)) {
        return 0;
    }
    if (zox_has(graph, ModelGraph) || zox_has(graph, NodeGraphStacked)) {
        const int successors = zox_get_links_count(world, from, NodeLink);
        if (successors > 1 || zox_get_links_count(world, to, NodeLink) ||
            (nodegraph_reaches(world, graph, from) && !nodegraph_has_stack_room(world, graph))) {
            return 0;
        }
        entity_array_d* inputs = zox_children_collect(world, to, zox_id(NodeInput));
        byte valid = 1;
        for (size_t i = 0; i < inputs->size && valid; i++) {
            const entity source = zox_get_link(world, inputs->data[i], VariableLink);
            if (source && zox_has(source, NodeOutput)) {
                valid = nodegraph_reaches(world, zox_get_parent(world, source), from);
            }
        }
        dispose_entity_array_d(inputs);
        if (!valid) {
            return 0;
        }
        const entity next = zox_get_link(world, from, NodeLink);
        if (next) {
            zox_unlink(world, from, NodeLink, next);
            new_link_single_node(world, to, next);
        }
    }
    new_link_single_node(world, from, to);
    return 1;
}

static void button_event_nodegraph_execution(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity node = zox_get_link(world, event.clicked, NodegraphSocketLink);
    if (!window || !zox_valid(node)) {
        return;
    }
    const entity source = zox_get_link(world, window, NodegraphSourceLink);
    if (zox_has(event.clicked, NodegraphExecOutput)) {
        zox_set_link(world, window, NodegraphSourceLink, source == node ? 0 : node);
    } else {
        const entity graph = zox_getv(window, Target);
        if (!nodegraph_change_execution(world, graph, source, node)) {
            return;
        }
        zox_unlink(world, window, NodegraphSourceLink, source);
        nodegraph_window_preview(world, window, graph, zox_getv(window, NodegraphPreviewSeed));
    }
    nodegraph_window_refresh(world, window);
}

static void nodegraph_exec_socket(ecs* world, entity list, int2 at, entity node, byte output, byte selected) {
    const color tint = selected ? (color) { 255, 211, 108, 255 } : (color) { 210, 221, 239, 255 };
    if (output && (zox_has(node, ModelEndNode) || zox_has(node, TextureOutputNode))) {
        nodegraph_view_socket(world, list, at, tint);
        return;
    }
    const entity socket = nodegraph_action_socket(world, list, at, tint, node,
        (ClickEvent) { button_event_nodegraph_execution });
    if (output) {
        zox_add(socket, NodegraphExecOutput);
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

static void nodegraph_view_collect_loose(ecs* world, entity graph, NodegraphViewNode_array_d* nodes) {
    if (zox_has(graph, NodeGraph)) {
        const size_t linked = nodes->size;
        entity_array_d* loose = zox_children_collect(world, graph, zox_id(Node));
        for (size_t i = 0; i < loose->size; i++) {
            nodegraph_view_add(nodes, loose->data[i], 0);
        }
        dispose_entity_array_d(loose);
        for (size_t i = linked; i < nodes->size; i++) {
            const NodegraphViewNode node = nodes->data[i];
            zox_each_link(world, node.node, NodeLink, next) {
                nodegraph_view_add(nodes, next, node.column + 1);
            }
        }
    }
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
zoxel_dynamic_array(NodegraphViewPlace)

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

typedef struct {
    ecs* world;
    entity list;
    entity node;
    int2 at;
    int width;
    int caption;
} NodegraphPropertyDraw;

static byte nodegraph_affects_preview(ecs* world, entity graph, entity target) {
    if (zox_has(target, NodeVariable)) {
        const ZoxName* name = zox_get(target, ZoxName);
        if (name && zox_has(graph, ModelGraph) && !strcmp(name->value, "size")) {
            return 1;
        }
        entity_array_d* inputs = zox_each_collect(world, ecs_pair(zox_id(VariableLink), target));
        byte used = 0;
        for (size_t i = 0; i < inputs->size && !used; i++) {
            used = nodegraph_reaches(world, graph, zox_get_parent(world, inputs->data[i]));
        }
        dispose_entity_array_d(inputs);
        return used;
    }
    const entity node = zox_has(target, Node) ? target : zox_get_parent(world, target);
    return nodegraph_reaches(world, graph, node);
}

static void nodegraph_commit_value(ecs* world, entity window, entity target, entity property, const char* text) {
    if (!zox_valid(window) || !zox_valid(target)) {
        return;
    }
    if (property) {
        if (model_nodegraph_edit_property(world, target, property, text) != 2) {
            return;
        }
        node_graph_edited(world, target);
    } else {
        byte count;
        nodegraph_value_options(world, target, &count);
        double selection;
        if ((count && !nodegraph_parse_values(text, &selection, 1, 0, count - 1, 1)) ||
            !nodegraph_edit_value(world, target, text)) {
            return;
        }
    }
    const entity graph = zox_getv(window, Target);
    if (nodegraph_affects_preview(world, graph, target)) {
        nodegraph_window_preview(world, window, graph, zox_getv(window, NodegraphPreviewSeed));
    }
    nodegraph_window_refresh(world, window);
}

static void button_event_nodegraph_enum(ecs* world, ClickEventData event) {
    const entity dropdown = zox_get_parent(world, zox_get_parent(world, event.clicked));
    const entity window = zox_get_parent_by_id(world, dropdown, zox_id(NodegraphUI));
    char value[16];
    snprintf(value, sizeof(value), "%u", zox_getv(event.clicked, ChildIndex));
    item_list_close(world, dropdown);
    nodegraph_commit_value(world, window, zox_getv(dropdown, Target), 0, value);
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

static void button_event_nodegraph_property_toggle(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity node = zox_getv(event.clicked, Target);
    const entity property = zox_get_link(world, event.clicked, NodegraphPropertyLink);
    const byte* value = property && zox_valid(node) ? zox_get_id(node, property) : NULL;
    if (value) {
        nodegraph_commit_value(world, window, node, property, *value ? "0" : "1");
    }
}

static void button_event_nodegraph_properties(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity node = zox_get_link(world, event.clicked, NodegraphPropertyLink);
    if (window && node) {
        if (ecs_has_pair(world, window, zox_id(NodegraphCollapsedLink), node)) {
            zox_unlink(world, window, NodegraphCollapsedLink, node);
        } else {
            zox_link(world, window, NodegraphCollapsedLink, node);
        }
        nodegraph_window_refresh(world, window);
    }
}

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
    const NodegraphViewLayout layout = nodegraph_view_measure(world, nodes, variables, preview_room, window);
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
        const int2 center = nodegraph_node_position(world, layout, node);
        const entity snapshot = steps_shown ? find_node_snapshot(world, preview, node.node) : 0;
        const entity icon = snapshot ? zox_get_link(world, snapshot, TextureLink) : 0;
        const TextureData* pixels = icon ? zox_get(icon, TextureData) : NULL;
        const byte selected = node.node == selected_node;
        const int size = nodegraph_snapshot_visible(pixels) ? nodegraph_view_icon * (1 + selected) : 0;
        nodegraph_step_label(world, node.node, label, sizeof(label));
        const int2 title = { center.x, center.y + nodegraph_title_offset };
        const byte terminal = zox_has(node.node, ModelEndNode) || zox_has(node.node, TextureOutputNode);
        spawn_nodegraph_role_button(world, list, label, title, (int2) { node.width - 4, layout.panel.y },
            nodegraph_view_font, zox_alignment_left, terminal ? zox_id(PanelExit) : zox_id(PanelHeader), node.node);
        nodegraph_exec_socket(world, list, (int2) { center.x - node.width / 2, center.y }, node.node, 0, 0);
        nodegraph_exec_socket(world, list, (int2) { center.x + node.width / 2, center.y }, node.node, 1, source == node.node);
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
                    const entity button = spawn_nodegraph_role_button(world, list, label,
                        (int2) { left + caption / 2, at.y }, (int2) { caption, pin_size.y },
                        nodegraph_pin_font, zox_alignment_left, zox_id(PanelCaption), pin);
                    zox_setv(button, ClickEvent, &button_event_nodegraph_pin);
                    zox_add(button, ClickOnPress);
                    nodegraph_variable_value(world, pin, label, sizeof(label));
                    const int field = pin_size.x - caption - 4;
                    nodegraph_spawn_pin_value(world, list, canvas, pin, label, (int2) { left + caption + 4 + field / 2, at.y },
                        (int2) { field, pin_size.y }, nodegraph_pin_font);
                } else {
                    spawn_nodegraph_view_pin(world, list, pin, at, pin_size, pin == source);
                }
                const int2 socket = nodegraph_pin_socket(node, center, side, p);
                nodegraph_action_socket(world, list, socket, pin == source ? color_white : info.tint, pin,
                    (ClickEvent) { button_event_nodegraph_pin });
                NodegraphViewPlace_array_d_add(pins, ((NodegraphViewPlace) { pin, socket }));
            }
            dispose_entity_array_d(children);
        }
        NodegraphPropertyMeasure measure = { 0 };
        model_nodegraph_property_rows(world, node.node, nodegraph_measure_property, &measure);
        NodegraphPropertyDraw properties = { world, list, node.node,
            { center.x, center.y - (pin_rows + 1) * nodegraph_pin_step },
            node.width - 20, measure.caption };
        if (measure.count) {
            const char* label = node.properties_open ? "Properties -" : "Properties +";
            const entity header = spawn_nodegraph_role_button(world, list, label, properties.at,
                (int2) { node.width - 20, layout.pin.y }, nodegraph_pin_font, zox_alignment_left, zox_id(PanelCaption), 0);
            zox_set_link(world, header, NodegraphPropertyLink, node.node);
            zox_setv(header, ClickEvent, &button_event_nodegraph_properties);
            properties.at.y -= nodegraph_pin_step;
            if (node.properties_open) {
                model_nodegraph_property_rows(world, node.node, nodegraph_draw_property, &properties);
            }
        }
        int below = center.y - properties.at.y - nodegraph_pin_step / 2;
        if (size) {
            const int2 at = { center.x, center.y - below - size / 2 - 8 };
            const entity well = spawn_styled_panel(world, list, at, (int2) { node.width - 20, size + 8 },
                zox_id(PanelInset), 5);
            nodegraph_view_layer(world, list, well, 3);
            const entity image = spawn_image(world, prefab_element, list, canvas, at, int2_single(size), float2_half,
                layer + 1 + selected * 2, 0, icon);
            nodegraph_view_layer(world, list, image, 4 + selected * 2);
            zox_add(image, NodegraphStepIcon);
            below += size + 16;
        }
        const int upper = nodegraph_title_offset + layout.panel.y / 2;
        const int2 card_at = { center.x, center.y + (upper - below) / 2 };
        const int2 card_size = { node.width, upper + below };
        const entity card = spawn_styled_panel(world, list, card_at, card_size, zox_id(PanelSurface), 6);
        zox_add(card, NodegraphCard);
        nodegraph_view_layer(world, list, card, 2);
    }
    if (zox_has(root, NodeGraph)) {
        const color execution = { 210, 221, 239, 255 };
        const int2 at = nodegraph_start_position(layout, variables->size);
        const entity button = spawn_nodegraph_role_button(world, list, "Start", at, layout.variables,
            nodegraph_view_font, zox_alignment_centre, zox_id(PanelEntry), root);
        zox_setv(button, ClickEvent, &button_event_nodegraph_start);
        const int2 socket = { at.x + layout.variables.x / 2, at.y };
        nodegraph_exec_socket(world, list, socket, root, 1, source == root);
        zox_each_link(world, root, NodeLink, next) {
            const size_t i = nodegraph_view_index(nodes, next);
            if (i < linked) {
                const NodegraphViewNode node = nodes->data[i];
                const int2 center = nodegraph_node_position(world, layout, node);
                const int2 end = { center.x - node.width / 2, center.y };
                const int gutter = socket.x + 20;
                const int2 points[] = { socket, { gutter, socket.y }, { gutter, end.y }, end };
                spawn_panel_wire(world, list, points, 4, execution, layer);
            }
        }
    }
    for (size_t i = 0; i < nodes->size; i++) {
        const NodegraphViewNode node = nodes->data[i];
        zox_each_link(world, node.node, NodeLink, next) {
            for (size_t j = 0; j < nodes->size; j++) {
                if (nodes->data[j].node == next) {
                    int2 points[6];
                    nodegraph_execution_route(world, layout, node, nodes->data[j], points);
                    const color tint = zox_has(next, NodeTrue) ? color_green : zox_has(next, NodeFalse) ? color_red :
                        (color) { 155, 174, 206, 255 };
                    spawn_panel_wire(world, list, points, 6, tint, layer);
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
        nodegraph_action_socket(world, list, socket, info.tint, variable, (ClickEvent) { button_event_nodegraph_variable });
        NodegraphViewPlace_array_d_add(pins, ((NodegraphViewPlace) { variable, socket }));
        nodegraph_variable_value(world, variable, label, sizeof(label));
        if (variable == source && label[0]) {
            nodegraph_spawn_pin_value(world, list, canvas, variable, label, (int2) { at.x, at.y - layout.panel.y - 6 },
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
        const int2 from = nodegraph_node_position(world, layout, node);
        const int2 at = { layout.right, from.y };
        const int2 start = { from.x + node.width / 2, from.y };
        const int2 end = { at.x - layout.result.x / 2, at.y };
        const color tint = { 155, 174, 206, 255 };
        if (node.column % nodegraph_view_wrap == int_min(layout.columns, nodegraph_view_wrap) - 1) {
            const int2 points[] = { start, end };
            spawn_panel_wire(world, list, points, 2, tint, layer);
        } else {
            const int gutter = start.x + 18;
            const int lane = from.y - (layout.rows - 1 - node.row) * layout.stride.y - layout.below - 24;
            const int2 points[] = { start, { gutter, from.y }, { gutter, lane },
                { end.x - 16, lane }, { end.x - 16, end.y }, end };
            spawn_panel_wire(world, list, points, 6, tint, layer);
        }
        nodegraph_view_socket(world, list, end, tint);
        const int body = nodegraph_result_icon + 20;
        const int2 card_at = { at.x, at.y - body / 2 };
        const entity card = spawn_styled_panel(world, list, card_at,
            (int2) { layout.result.x, layout.result.y + body }, zox_id(PanelSurface), 6);
        nodegraph_view_layer(world, list, card, 2);
        spawn_nodegraph_role_button(world, list, "Result", at, (int2) { layout.result.x - 4, layout.result.y },
            nodegraph_view_font, zox_alignment_centre, zox_id(PanelHeader), 0);
        const int2 preview_at = { at.x, at.y - layout.result.y / 2 - body / 2 };
        const entity well = spawn_styled_panel(world, list, preview_at,
            (int2) { layout.result.x - 16, nodegraph_result_icon + 8 }, zox_id(PanelInset), 5);
        nodegraph_view_layer(world, list, well, 3);
        const entity image = spawn_image(world, prefab_element, list, canvas, preview_at,
            int2_single(nodegraph_result_icon), float2_half, layer + 1, 0, result);
        nodegraph_view_layer(world, list, image, 4);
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
            const byte nearby = first_band == last_band && last_column == first_column + 1 && outgoing < incoming;
            if (nearby) {
                const int2 points[] = { from, { outgoing, from.y }, { outgoing, pin.position.y }, pin.position };
                spawn_panel_wire(world, list, points, 4, tint, layer);
            } else {
                const int2 points[] = { from, { outgoing, from.y }, { outgoing, source_lane },
                    { corridor, source_lane }, { corridor, target_lane }, { incoming, target_lane },
                    { incoming, pin.position.y }, pin.position };
                spawn_panel_wire(world, list, points, 8, tint, layer);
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
            if (zox_has(child, PanGridPeriod)) {
                continue;
            }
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
        if (!zox_get_child_by_id(world, list, zox_id(PanGridPeriod))) {
            spawn_pan_grid(world, list);
        }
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

static entity nodegraph_value_type(ecs* world, entity value) {
    const entity types[] = { zox_id(ByteValue), zox_id(IntValue), zox_id(FloatValue),
        zox_id(Byte3Value), zox_id(Int3Value), zox_id(Float3Value), zox_id(ColorValue) };
    for (size_t i = 0; i < sizeof(types) / sizeof(*types); i++) {
        if (zox_has_id(value, types[i])) {
            return types[i];
        }
    }
    return 0;
}

// A data source is either a graph variable or an output that runs before its input.
byte nodegraph_wire(ecs* world, entity input, entity source) {
    if (!zox_valid(input) || !zox_has(input, NodeInput)) {
        return 0;
    }
    const entity old = zox_get_link(world, input, VariableLink);
    if (source == old) {
        return 0;
    }
    if (!source) {
        zox_unlink(world, input, VariableLink, old);
        node_graph_edited(world, input);
        return 1;
    }
    const entity node = zox_get_parent(world, input);
    const entity graph = get_nodegraph_root(world, node);
    if (!zox_valid(source) || !graph || (!zox_has(source, NodeOutput) && !zox_has(source, NodeVariable)) ||
        get_nodegraph_root(world, source) != graph) {
        return 0;
    }
    const entity local_type = nodegraph_value_type(world, input);
    const entity expected_value = local_type || !old ? local_type : nodegraph_value_type(world, old);
    const entity given_value = nodegraph_value_type(world, source);
    const char* expected = nodegraph_pin_info(world, input).type;
    const char* given = nodegraph_pin_info(world, source).type;
    if (expected_value ? expected_value != given_value : expected && (!given || strcmp(expected, given))) {
        return 0;
    }
    byte options;
    if (nodegraph_value_options(world, input, &options) && zox_has(source, ByteValue) &&
        zox_getv(source, ByteValue) >= options) {
        return 0;
    }
    if (expected && !strcmp(expected, "Shape")) {
        const entity asset = zox_get_link(world, source, ValueLink);
        if (asset && !zox_has_id(asset, zox_has(graph, TextureGraph) ? zox_id(Shape2) : zox_id(Shape3))) {
            return 0;
        }
    }
    const entity from = zox_has(source, NodeOutput) ? zox_get_parent(world, source) : 0;
    if (from == node) {
        return 0;
    }
    if (from && !nodegraph_reaches(world, from, node)) {
        if (!zox_has(graph, NodeGraph) || zox_get_parent(world, from) != graph ||
            nodegraph_reaches(world, graph, from) || !nodegraph_reaches(world, graph, node) ||
            zox_get_links_count(world, from, NodeLink) || !nodegraph_has_stack_room(world, graph)) {
            return 0;
        }
        insert_node_before(world, from, node);
    }
    zox_set_link(world, input, VariableLink, source);
    node_graph_edited(world, node);
    return 1;
}

// a pin clicked: an input wires to the window's chosen source, an output becomes the source
void button_event_nodegraph_pin(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity socket = zox_get_link(world, event.clicked, NodegraphSocketLink);
    const entity pin = socket ? socket : zox_getv(event.clicked, Target);
    if (!window || !zox_valid(pin)) {
        return;
    }
    const entity source = zox_get_link(world, window, NodegraphSourceLink);
    if (zox_has(pin, NodeInput) && zox_valid(source)) {
        if (!nodegraph_wire(world, pin, source)) {
            return;
        }
        zox_unlink(world, window, NodegraphSourceLink, source);
        const entity graph = zox_getv(window, Target);
        if (nodegraph_affects_preview(world, graph, pin)) {
            nodegraph_window_preview(world, window, graph, zox_getv(window, NodegraphPreviewSeed));
        }
    } else if (zox_has(pin, NodeOutput)) {
        zox_set_link(world, window, NodegraphSourceLink, pin);
    }
    nodegraph_window_refresh(world, window);
}

// a variable clicked: inspected, and the source for the next input clicked
void button_event_nodegraph_variable(ecs* world, ClickEventData event) {
    const entity window = zox_get_parent_by_id(world, event.clicked, zox_id(NodegraphUI));
    const entity socket = zox_get_link(world, event.clicked, NodegraphSocketLink);
    const entity variable = socket ? socket : zox_getv(event.clicked, Target);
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
#define nodegraph_menu_disconnect 248
#define nodegraph_menu_move 249
#define nodegraph_menu_byte 244
#define nodegraph_menu_int 245
#define nodegraph_menu_float 246
#define nodegraph_menu_color 247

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
    if (kind == nodegraph_menu_move) {
        zox_set_link(world, window, NodegraphMoveLink, zox_getv(event.clicked, Target));
        nodegraph_window_refresh(world, window);
        return;
    }
    lint seed = zox_getv(window, NodegraphPreviewSeed);
    byte regenerate = 1;
    if (kind == nodegraph_menu_seed) {
        zox_setv(window, NodegraphPreviewSeed, ++seed);
    } else if (kind == nodegraph_menu_disconnect) {
        if (!nodegraph_wire(world, zox_getv(event.clicked, Target), 0)) {
            return;
        }
    } else if (kind == nodegraph_menu_delete) {
        const entity victim = zox_getv(event.clicked, Target);
        regenerate = nodegraph_affects_preview(world, graph, victim);
        if (zox_has(victim, Node)) {
            remove_node(world, victim);
        } else if (zox_has(victim, NodeVariable)) {
            node_graph_edited(world, victim);
            zox_delete(victim);
        }
    } else if (!kind || (kind >= nodegraph_menu_byte && kind <= nodegraph_menu_color)) {
        regenerate = 0;
        entity variables[64];
        const uint count = zox_get_children_by_id(world, graph, variables, 64, zox_id(NodeVariable));
        if (count == node_stack_variables) {
            return;
        }
        char name[32];
        uint number = count;
        do {
            snprintf(name, sizeof(name), "variable %u", ++number);
        } while (find_node_variable(world, graph, name));
        const entity variable = spawn_node_variable(world, graph, name);
        if (kind == nodegraph_menu_byte) {
            zox_setv(variable, ByteValue, 0);
        } else if (kind == nodegraph_menu_int) {
            zox_setv(variable, IntValue, 0);
        } else if (kind == nodegraph_menu_float) {
            zox_setv(variable, FloatValue, 0);
        } else if (kind == nodegraph_menu_color) {
            zox_setv(variable, ColorValue, color_white);
        } else {
            zox_setv(variable, Byte3Value, byte3_single(8));
        }
        node_graph_edited(world, graph);
        zox_set_link(world, window, NodegraphSourceLink, variable);
    } else if (kind <= node_kinds_count) {
        const NodeKind definition = node_kinds[kind - 1];
        if (definition.graph_type && !zox_has_id(graph, definition.graph_type)) {
            return;
        }
        // at the right click: the menu's first item's place, half a panel left of it
        const entity node = definition.spawn(world);
        zox_set_parent_non_fragment(world, node, graph);
        regenerate = !zox_get_link(world, graph, NodeLink);
        if (regenerate) {
            new_link_single_node(world, graph, node);   // a new graph's first node: where it starts
        }
        if (zox_has(event.clicked, NodegraphPlace)) {
            zox_setv(node, NodegraphPlace, zox_getv(event.clicked, NodegraphPlace));
        }
    }
    if (regenerate) {
        nodegraph_window_preview(world, window, graph, seed);
    }
    nodegraph_window_refresh(world, window);
}

// the node or variable whose panel is at (zoom 1), 0 if none
static entity nodegraph_view_at(ecs* world, entity list, int2 at) {
    iter children = zox_children(world, list);
    while (zox_children_next(children)) {
        for (int i = 0; i < children.count; i++) {
            const entity child = children.entities[i];
            const entity socket = zox_has(child, NodegraphExecOutput) ? 0 : zox_get_link(world, child, NodegraphSocketLink);
            const entity target = socket ? socket : zox_has(child, Target) ? zox_getv(child, Target) : 0;
            const PanBase* base = zox_get(child, PanBase);
            if (!base || !zox_valid(target) ||
                !(zox_has(target, Node) || zox_has(target, NodeVariable) || zox_has(target, NodeInput)) ||
                zox_has(child, NodegraphValueField) || zox_has(child, NodegraphMenuKind) ||
                zox_get_link(world, child, NodegraphPropertyLink)) {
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
    const int2 size = { 192, nodegraph_view_panel.y };
    const int2 viewport = zox_getv(list, LayoutSize);
    const int y = (int) roundf(at.y * zoom) + zox_getv(list, ListScrollY);
    const int x = (int) roundf(at.x * zoom) - zox_getv(list, ListScrollX);
    const int step = size.y + 2;
    const int rows = int_max(1, (viewport.y / 2 + abs(y) - size.y / 2) / step);
    const int column = index / rows, row = index % rows;
    const int2 position = {
        at.x + (int) ((x > 0 ? -1 : 1) * (column * size.x + size.x / 2) / zoom),
        at.y + (int) ((row + up) * step * (up ? 1 : -1) / zoom)
    };
    // over the panels it opens on
    const entity item = spawn_nodegraph_view_button(world, list, label, position, size,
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
    const entity moving = zox_get_link(world, window, NodegraphMoveLink);
    if (zox_valid(moving)) {
        zox_setv(moving, NodegraphPlace, at);
        zox_unlink(world, window, NodegraphMoveLink, moving);
        nodegraph_window_refresh(world, window);
        return;
    }
    const entity under = nodegraph_view_at(world, list, at);
    nodegraph_window_redraw(world, window);     // an open menu closes, then this one
    char label[80];
    int index = 0;
    const byte up = at.y * zox_getv(list, ListZoom) + zox_getv(list, ListScrollY) < 0;    // below the view's middle
    if (under) {
        if (zox_has(under, NodeInput)) {
            if (zox_get_link(world, under, VariableLink)) {
                spawn_nodegraph_menu_item(world, list, "Disconnect", at, index, up, nodegraph_menu_disconnect, under);
            }
            return;
        }
        char name[64];
        get_editor_entity_label(world, under, name, sizeof(name));
        snprintf(label, sizeof(label), "delete %s", name);
        spawn_nodegraph_menu_item(world, list, label, at, index++, up, nodegraph_menu_delete, under);
        if (zox_has(under, Node)) {
            spawn_nodegraph_menu_item(world, list, "Move node", at, index, up, nodegraph_menu_move, under);
        }
        return;
    }
    spawn_nodegraph_menu_item(world, list, "+ vector", at, index++, up, 0, graph);
    for (byte kind = 1; kind <= node_kinds_count; kind++) {
        const NodeKind definition = node_kinds[kind - 1];
        if (definition.graph_type && !zox_has_id(graph, definition.graph_type)) {
            continue;
        }
        snprintf(label, sizeof(label), "+ %s", definition.name);
        spawn_nodegraph_menu_item(world, list, label, at, index++, up, kind, graph);
    }
    spawn_nodegraph_menu_item(world, list, "save graph", at, index++, up, nodegraph_menu_save, graph);
    spawn_nodegraph_menu_item(world, list, "open saved", at, index++, up, nodegraph_menu_open, graph);
    if (zox_get_link(world, window, NodegraphPreviewLink)) {
        spawn_nodegraph_menu_item(world, list, "next seed", at, index++, up, nodegraph_menu_seed, graph);
        spawn_nodegraph_menu_item(world, list, zox_has(window, NodegraphStepsHidden) ? "show steps" : "hide steps", at,
            index++, up, nodegraph_menu_steps, graph);
    }
    const char* variable_kinds[] = { "+ byte", "+ integer", "+ float", "+ color" };
    for (byte i = 0; i < sizeof(variable_kinds) / sizeof(*variable_kinds); i++) {
        spawn_nodegraph_menu_item(world, list, variable_kinds[i], at, index++, up, nodegraph_menu_byte + i, graph);
    }
}

// Enter commits a typed pin, variable, or property value.
void nodegraph_value_submit_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity field = it->entities[i];
        zox_remove(field, TextInputSubmitted);
        const entity window = zox_get_parent_by_id(world, field, zox_id(NodegraphUI));
        char* text = input_field_value(world, field);
        nodegraph_commit_value(world, window, zox_getv(field, Target),
            zox_get_link(world, field, NodegraphPropertyLink), text);
        free(text);
    }
}

// redrawn with its preview once it's run (its stack done) and its icons are baked (polled while the window's open)
void nodegraph_preview_wait(ecs* world, entity window) {
    const entity preview = zox_valid(window) ? zox_get_link(world, window, NodegraphPreviewLink) : 0;
    if (!zox_valid(preview) || zox_getv(window, NodegraphPreviewPending)) {
        return;
    }
    entity_array_d* snapshots = zox_children_collect(world, preview, zox_id(NodeSnapshot));
    const byte running = texture_generating(world, preview);
    byte baked = !running;
    for (size_t i = 0; i < snapshots->size && baked; i++) {
        const entity icon = zox_get_link(world, snapshots->data[i], TextureLink);
        const TextureData* pixels = zox_valid(icon) ? zox_get(icon, TextureData) : NULL;
        baked = pixels && pixels->length;
    }
    dispose_entity_array_d(snapshots);
    if (baked) {
        const entity graph = zox_get_link(world, window, NodegraphPreviewGraphLink);
        const GraphStack* stack = zox_valid(graph) ? zox_get(graph, GraphStack) : NULL;
        if (stack && stack->count) {
            const entity step = stack->steps[stack->count - 1].node;
            const entity original = zox_get_link(world, step, NodePreviewOriginalLink);
            const entity last = find_node_snapshot(world, preview, original ? original : step);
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

enum {
    nodegraph_preview_queued = 1,
    nodegraph_preview_prepared,
    nodegraph_preview_stale
};

static void nodegraph_prepare_preview_delayed(ecs* world, entity window);

static void nodegraph_start_preview_delayed(ecs* world, entity window) {
    if (!zox_valid(window)) {
        return;
    }
    if (zox_getv(window, NodegraphPreviewPending) == nodegraph_preview_stale) {
        zox_setm(window, NodegraphPreviewPending, nodegraph_preview_queued);
        delay_event(world, &nodegraph_prepare_preview_delayed, window, 0);
        return;
    }
    const entity graph = zox_get_link(world, window, NodegraphPreviewGraphLink);
    zox_setm(window, NodegraphPreviewPending, 0);
    const entity preview = graph ? node_preview_spawn(world, graph, window, zox_getv(window, NodegraphPreviewSeed)) : 0;
    if (preview) {
        zox_set_link(world, window, NodegraphPreviewLink, preview);
        delay_event(world, &nodegraph_preview_wait, window, 0.1);
    } else {
        zox_delete_safe(graph);
        nodegraph_window_refresh(world, window);
    }
}

static void nodegraph_prepare_preview_delayed(ecs* world, entity window) {
    if (!zox_valid(window)) {
        return;
    }
    const entity old = zox_get_link(world, window, NodegraphPreviewLink);
    if (zox_valid(old) && texture_generating(world, old)) {
        delay_event(world, &nodegraph_prepare_preview_delayed, window, 0.1);
        return;
    }
    zox_delete_safe(old);
    zox_delete_safe(zox_get_link(world, window, NodegraphPreviewGraphLink));
    zox_setm(window, NodegraphPreviewPending, nodegraph_preview_prepared);
    const entity edited = zox_getv(window, Target);
    if (zox_valid(edited) && zox_get_link(world, edited, NodeLink) &&
        (zox_has(edited, ModelGraph) || zox_has(edited, TextureGraph))) {
        zox_set_link(world, window, NodegraphPreviewGraphLink, clone_nodegraph_for_preview(world, edited, window));
    }
    delay_event(world, &nodegraph_start_preview_delayed, window, 0);
}

// Debounce edits and finish the current isolated run before starting another.
void nodegraph_window_preview(ecs* world, entity window, entity graph, lint seed) {
    if (!zox_valid(window) || !zox_valid(graph) || zox_has(window, NodegraphCapture)) {
        return;
    }
    zox_setv(window, NodegraphPreviewSeed, seed);
    const byte pending = zox_getv(window, NodegraphPreviewPending);
    if (!pending) {
        zox_setm(window, NodegraphPreviewPending, nodegraph_preview_queued);
        delay_event(world, &nodegraph_prepare_preview_delayed, window, 0.1);
    } else if (pending == nodegraph_preview_prepared) {
        zox_setm(window, NodegraphPreviewPending, nodegraph_preview_stale);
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
    zox_setv(e4.x, NodegraphPreviewPending, 0);
    make_list_pannable(world, e4.w);
    zox_add(e4.w, NodegraphView);
    if (capture) {
        zox_add(e4.x, NodegraphCapture);
        if (preview) {
            zox_link(world, e4.x, NodegraphPreviewLink, preview);
            zox_set_parent_non_fragment(world, preview, e4.x);
        }
    } else {
        delay_event(world, &nodegraph_prepare_preview_delayed, e4.x, 0.1);
        zox_setv(e4.x, NodegraphPreviewPending, nodegraph_preview_queued);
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
