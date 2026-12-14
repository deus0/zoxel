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
//  - a model graph's preview (node_preview_spawn): run on a model of its own, each node's step an icon over it, the
//    clicked node's bigger; its menu has its next seed and folds the icons away
//  - a right click on a node or variable: delete it; a variable clicked: its value to type in under it (Enter sets it)
//  - its menu saves the graph to res/graphs/<name>.graph (nodes/fun/save.c) and opens the saved one
#define nodegraph_view_max 128
#define nodegraph_view_panel ((int2) { 100, 24 })
#define nodegraph_view_spacing ((int2) { 200, 36 })     // a panel and its pins both sides, apart
#define nodegraph_view_font 12
#define nodegraph_view_icon 30     // a preview's step over its node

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
} NodegraphViewNode;

// the graph's nodes from its starts, breadth first: each one's column and row, returns how many
int get_nodegraph_view_nodes(ecs* world, entity root, NodegraphViewNode* nodes, int max) {
    int count = 0;
    if (zox_has(root, NodeGraph)) {
        for (int i = 0; count < max; i++) {
            const entity start = zox_get_link_index(world, root, NodeLink, i);
            if (!start) {
                break;
            }
            nodes[count++] = (NodegraphViewNode) { start, 0, 0 };
        }
    } else if (zox_valid(root)) {
        nodes[count++] = (NodegraphViewNode) { root, 0, 0 };
    }
    int rows[nodegraph_view_max] = { 0 };
    for (int i = 0; i < count; i++) {
        nodes[i].row = rows[0]++;
    }
    for (int i = 0; i < count; i++) {
        for (int j = 0; count < max; j++) {
            const entity next = zox_get_link_index(world, nodes[i].node, NodeLink, j);
            if (!next) {
                break;
            }
            byte seen = 0;
            for (int k = 0; k < count && !seen; k++) {
                seen = nodes[k].node == next;
            }
            if (!seen) {
                const int column = int_min(nodes[i].column + 1, nodegraph_view_max - 1);
                nodes[count++] = (NodegraphViewNode) { next, column, rows[column]++ };
            }
        }
    }
    return count;
}

// a node's place in the view: columns left to right, each column's rows centred; past nodegraph_view_wrap columns
//  it wraps like text, a band under the last (a shirt's 43 boxes in a chain ran off in one row)
#define nodegraph_view_wrap 8
int2 nodegraph_view_place(NodegraphViewNode node, int columns, int rows, int most_rows) {
    const int shown = int_min(columns, nodegraph_view_wrap);
    const int bands = (columns + nodegraph_view_wrap - 1) / nodegraph_view_wrap;
    const int band = node.column / nodegraph_view_wrap;
    const int column = node.column % nodegraph_view_wrap;
    const int band_rows = most_rows + 1;    // a row apart
    return (int2) {
        (int) ((column - (shown - 1) * 0.5f) * nodegraph_view_spacing.x),
        (int) (((rows - 1) * 0.5f - node.row + ((bands - 1) * 0.5f - band) * band_rows) * nodegraph_view_spacing.y)
    };
}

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
        snprintf(text, size, "%.2f", zox_getv(variable, FloatValue));
    } else if (zox_has(variable, Int3Value)) {
        const int3 v = zox_getv(variable, Int3Value);
        snprintf(text, size, "%i %i %i", v.x, v.y, v.z);
    } else if (zox_has(variable, Byte3Value)) {
        const byte3 v = zox_getv(variable, Byte3Value);
        snprintf(text, size, "%u %u %u", v.x, v.y, v.z);
    } else if (zox_has(variable, Float3Value)) {
        const float3 v = zox_getv(variable, Float3Value);
        snprintf(text, size, "%.2f %.2f %.2f", v.x, v.y, v.z);
    }
}

// sets a variable's value from text, by its type; 1 if it read
byte nodegraph_variable_parse(ecs* world, entity variable, const char* text) {
    int3 i = int3_zero;
    float3 f = float3_zero;
    if (zox_has(variable, IntValue) && sscanf(text, "%i", &i.x) == 1) {
        zox_setv(variable, IntValue, i.x);
    } else if (zox_has(variable, ByteValue) && sscanf(text, "%i", &i.x) == 1) {
        zox_setv(variable, ByteValue, (byte) int_clamp(i.x, 0, 255));
    } else if (zox_has(variable, FloatValue) && sscanf(text, "%f", &f.x) == 1) {
        zox_setv(variable, FloatValue, f.x);
    } else if (zox_has(variable, Int3Value) && sscanf(text, "%i %i %i", &i.x, &i.y, &i.z) == 3) {
        zox_setv(variable, Int3Value, i);
    } else if (zox_has(variable, Byte3Value) && sscanf(text, "%i %i %i", &i.x, &i.y, &i.z) == 3) {
        zox_setv(variable, Byte3Value, ((byte3) { int_clamp(i.x, 0, 255), int_clamp(i.y, 0, 255), int_clamp(i.z, 0, 255) }));
    } else if (zox_has(variable, Float3Value) && sscanf(text, "%f %f %f", &f.x, &f.y, &f.z) == 3) {
        zox_setv(variable, Float3Value, f);
    } else {
        return 0;
    }
    return 1;
}

// a variable's row: its name and value
static void nodegraph_variable_label(ecs* world, entity variable, char* text, uint size) {
    char value[64];
    nodegraph_variable_value(world, variable, value, sizeof(value));
    snprintf(text, size, "%s %s", zox_has(variable, ZoxName) ? zox_get(variable, ZoxName)->value : "?", value);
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
    zox_setv(e2.x, Layer, layer);
    zox_setv(e2.y, Layer, layer + 1);
    zox_setv(e2.x, Target, target);
    zox_setv(e2.x, ClickEvent, ((ClickEvent) { &button_event_nodegraph_node }).value);
    // its text fits it, and zooms with it (TextFit)
    zox_add(e2.y, TextFit);
    zox_setv(e2.y, TextFitFontSize, font);
    zox_setv(e2.y, TextFitWidth, size.x);
    return e2.x;
}

static entity spawn_nodegraph_view_panel(ecs* world, entity list, const char* text, int2 position, color outline,
    entity target)
{
    return spawn_nodegraph_view_button(world, list, text, position, nodegraph_view_panel, nodegraph_view_font, outline,
        target, 4);
}

// a pin's button on a panel's edge (an input left, an output right): clicked, it wires (button_event_nodegraph_pin)
#define nodegraph_view_pin ((int2) { 44, 12 })
void button_event_nodegraph_pin(ecs* world, ClickEventData event);
void button_event_nodegraph_variable(ecs* world, ClickEventData event);
void button_event_nodegraph_create(ecs* world, ClickEventData event);
void nodegraph_window_preview(ecs* world, entity window, entity graph, lint seed);

static entity spawn_nodegraph_view_pin(ecs* world, entity list, entity pin, int2 position, byte chosen) {
    char role[32];
    get_editor_entity_label(world, pin, role, sizeof(role));
    const color outline = chosen ? color_white : zox_has(pin, NodeOutput) ? (color) { 200, 170, 70, 255 } :
        (color) { 90, 140, 200, 255 };
    const entity e = spawn_nodegraph_view_button(world, list, role, position, nodegraph_view_pin, 8, outline, pin, 4);
    zox_setv(e, ClickEvent, ((ClickEvent) { &button_event_nodegraph_pin }).value);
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

// fills the window's pan view with the graph: its nodes and their pins, links, wires and variables, its created nodes
//  not linked yet in a column before the starts
void fill_nodegraph_view(ecs* world, entity list, entity root) {
    NodegraphViewNode nodes[nodegraph_view_max];
    int count = get_nodegraph_view_nodes(world, root, nodes, nodegraph_view_max);
    int columns = 1, most_rows = 1, rows[nodegraph_view_max] = { 0 };
    for (int i = 0; i < count; i++) {
        columns = int_max(columns, nodes[i].column + 1);
        most_rows = int_max(most_rows, ++rows[nodes[i].column]);
    }
    int2 places[nodegraph_view_max];
    for (int i = 0; i < count; i++) {
        places[i] = nodegraph_view_place(nodes[i], columns, rows[nodes[i].column], most_rows);
    }
    // created, not linked: a column before the first
    const int first_x = (int) (-(int_min(columns, nodegraph_view_wrap) - 1) * 0.5f * nodegraph_view_spacing.x);
    int left = first_x - nodegraph_view_spacing.x;
    if (zox_has(root, NodeGraph)) {
        entity loose[32];
        const uint loose_count = zox_get_children_by_id(world, root, loose, 32, zox_id(Node));
        int row = 0;
        for (uint i = 0; i < loose_count && count < nodegraph_view_max; i++) {
            if (!nodegraph_view_linked(world, root, loose[i])) {
                // where it was made (a right click's menu), else down a column before the starts
                const byte placed = zox_has(loose[i], NodegraphPlace);
                places[count] = placed ? zox_getv(loose[i], NodegraphPlace) : (int2) { left, -row * nodegraph_view_spacing.y };
                row += !placed;
                nodes[count++] = (NodegraphViewNode) { loose[i], -1, row };
            }
        }
        if (row) {
            left -= nodegraph_view_spacing.x;
        }
    }
    const entity window = zox_get_parent_by_id(world, list, zox_id(NodegraphUI));
    const entity source = window ? zox_get_link(world, window, NodegraphSourceLink) : 0;
    NodegraphViewPlace pins[nodegraph_view_max * 2];
    int pins_count = 0;
    char label[128];
    const entity preview = window ? zox_get_link(world, window, NodegraphPreviewLink) : 0;
    const byte steps_shown = window && !zox_has(window, NodegraphStepsHidden);
    const entity canvas = zox_get_parent_by_id(world, list, zox_id(Canvas));
    for (int i = 0; i < count; i++) {
        get_editor_entity_label(world, nodes[i].node, label, sizeof(label));
        spawn_nodegraph_view_panel(world, list, label, places[i], editor_button_outline, nodes[i].node);
        // its step in the preview, an icon over it
        //  (the selected node's bigger, over the others; none if they're hidden)
        const entity snapshot = steps_shown ? find_node_snapshot(world, preview, nodes[i].node) : 0;
        const entity icon = snapshot ? zox_get_link(world, snapshot, TextureLink) : 0;
        if (zox_valid(icon) && zox_get(icon, TextureData)->length) {
            const byte selected = nodes[i].node == zox_get_link(world, window, NodegraphSelectedLink);
            const int side = selected ? nodegraph_view_icon * 3 : nodegraph_view_icon;
            const int2 at = { places[i].x, places[i].y + (nodegraph_view_panel.y + side) / 2 + 2 };
            const entity image = spawn_image(world, prefab_element, list, canvas, at, int2_single(side), float2_half,
                zox_getv(list, Layer) + 4 + selected * 2, 0, icon);
            zox_add(image, NodegraphStepIcon);
        }
        // its pins: inputs down its left edge, outputs its right
        for (byte output = 0; output < 2; output++) {
            entity node_pins[8];
            const uint n = zox_get_children_by_id(world, nodes[i].node, node_pins, 8,
                output ? zox_id(NodeOutput) : zox_id(NodeInput));
            for (uint j = 0; j < n && pins_count < nodegraph_view_max * 2; j++) {
                const int x = places[i].x + (output ? 1 : -1) * (nodegraph_view_panel.x + nodegraph_view_pin.x) / 2;
                const int y = places[i].y + (int) (((n - 1) * 0.5f - j) * (nodegraph_view_pin.y + 2));
                pins[pins_count++] = (NodegraphViewPlace) { node_pins[j], (int2) { x, y } };
                spawn_nodegraph_view_pin(world, list, node_pins[j], (int2) { x, y }, node_pins[j] == source);
            }
        }
    }
    // links: from a node's right edge to the next's left edge
    const byte layer = zox_getv(list, Layer) + 3;
    for (int i = 0; i < count; i++) {
        for (int j = 0; ; j++) {
            const entity next = zox_get_link_index(world, nodes[i].node, NodeLink, j);
            if (!next) {
                break;
            }
            for (int k = 0; k < count; k++) {
                if (nodes[k].node != next) {
                    continue;
                }
                const color line = zox_has(next, NodeTrue) ? color_green : zox_has(next, NodeFalse) ? color_red :
                    (color) { 160, 170, 200, 255 };
                spawn_ui_line2(world, list,
                    (int2) { places[i].x + nodegraph_view_panel.x / 2, places[i].y },
                    (int2) { places[k].x - nodegraph_view_panel.x / 2, places[k].y },
                    float2_half, float2_half, line, 2, 0, float2_zero, int2_zero, layer);
            }
        }
    }
    // variables down the left, before the first column (and the created nodes)
    if (zox_has(root, NodeGraph)) {
        entity variables[64];
        const uint variables_count = zox_get_children_by_id(world, root, variables, 64, zox_id(NodeVariable));
        for (uint i = 0; i < variables_count && pins_count < nodegraph_view_max * 2; i++) {
            nodegraph_variable_label(world, variables[i], label, sizeof(label));
            const int2 at = { left, (int) (((variables_count - 1) * 0.5f - i) * nodegraph_view_spacing.y) };
            const entity panel = spawn_nodegraph_view_panel(world, list, label, at,
                variables[i] == source ? color_white : (color) { 170, 150, 60, 255 }, variables[i]);
            zox_setv(panel, ClickEvent, ((ClickEvent) { &button_event_nodegraph_variable }).value);
            pins[pins_count++] = (NodegraphViewPlace) { variables[i], (int2) { at.x + nodegraph_view_panel.x / 2, at.y } };
            // chosen: its value to type in, under it (set on Enter, nodegraph_value_submit_event)
            nodegraph_variable_value(world, variables[i], label, sizeof(label));
            if (variables[i] == source && label[0]) {
                const entity2 field = spawn_button(world, prefab_button, list, label,
                    (int2) { at.x, at.y - nodegraph_view_panel.y - 2 }, nodegraph_view_panel, float2_half,
                    zox_alignment_centre, nodegraph_view_font, (byte2) { 4, 2 }, editor_button_fill, color_white,
                    editor_color_font, editor_color_fonto);
                zox_add(field.x, TextLabel);
                zox_add(field.x, TextInput);
                zox_add(field.x, TextInputSubmit);
                zox_add(field.x, NodegraphValueField);
                zox_setv(field.x, Target, variables[i]);
                zox_setv(field.x, ClickEvent, &on_click_input_field);
                zox_setv(field.x, Layer, zox_getv(list, Layer) + 4);
                zox_setv(field.y, Layer, zox_getv(list, Layer) + 5);
                // its text zooms with the view, as the panels' (TextFit)
                zox_add(field.y, TextFit);
                zox_setv(field.y, TextFitFontSize, nodegraph_view_font);
                zox_setv(field.y, TextFitWidth, nodegraph_view_panel.x);
            }
        }
    }
    // wires: an output's or a variable's to each input wired to it
    for (int i = 0; i < pins_count; i++) {
        const entity wired = zox_has(pins[i].e, NodeInput) ? zox_get_link(world, pins[i].e, VariableLink) : 0;
        byte found;
        const int2 from = nodegraph_view_find(pins, pins_count, wired, &found);
        if (wired && found) {
            spawn_ui_line2(world, list, from, (int2) { pins[i].position.x - nodegraph_view_pin.x / 2, pins[i].position.y },
                float2_half, float2_half, (color) { 220, 190, 80, 255 }, 2, 0, float2_zero, int2_zero, layer);
        }
    }
}

// zoomed out to fit it all (to half at least), a frame after its panels spawned (their zoom 1 places readable)
void nodegraph_window_fit_delayed(ecs* world, entity window) {
    const entity list = zox_valid(window) ? get_editor_window_list(world, window) : 0;
    if (!list) {
        return;
    }
    int2 low = int2_zero, high = int2_zero;
    entity children[nodegraph_view_max * 2];
    const uint count = zox_get_children(world, list, children, nodegraph_view_max * 2);
    for (uint i = 0; i < count; i++) {
        if (zox_has(children[i], Target) && zox_has(children[i], LayoutPosition)) {
            const int2 p = zox_getv(children[i], LayoutPosition);
            low = (int2) { int_min(low.x, p.x - nodegraph_view_panel.x), int_min(low.y, p.y - nodegraph_view_panel.y) };
            high = (int2) { int_max(high.x, p.x + nodegraph_view_panel.x), int_max(high.y, p.y + nodegraph_view_panel.y) };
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
    entity children[nodegraph_view_max * 2];
    const uint count = zox_get_children(world, list, children, nodegraph_view_max * 2);
    for (uint i = 0; i < count; i++) {
        const entity target = zox_has(children[i], Target) ? zox_getv(children[i], Target) : 0;
        if (!zox_valid(target) || !(zox_has(target, Node) || zox_has(target, NodeVariable)) || !zox_has(children[i], PanBase) ||
            zox_has(children[i], NodegraphValueField)) {
            continue;
        }
        const int4 box = zox_getv(children[i], PanBase);
        if (abs(at.x - box.x) <= box.z / 2 && abs(at.y - box.y) <= box.w / 2) {
            return target;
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
        if (window && nodegraph_variable_parse(world, zox_getv(field, Target), text)) {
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
    entity snapshots[nodegraph_snapshots_max];
    const uint count = zox_get_children_by_id(world, preview, snapshots, nodegraph_snapshots_max, zox_id(NodeSnapshot));
    byte baked = count && !zox_has(preview, Generating);
    for (uint i = 0; i < count && baked; i++) {
        const entity icon = zox_get_link(world, snapshots[i], TextureLink);
        baked = zox_valid(icon) && zox_get(icon, TextureData)->length;
    }
    if (baked) {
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
entity spawn_nodegraph_window(ecs* world, entity canvas, entity graph) {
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
        (int2) { canvas_size.x * 3 / 5, canvas_size.y * 3 / 5 }, nodegraph_view_font, editor_icon_nodegraph);
    zox_remove(e4.x, Docked);   // over the game view, not a side's dock (a tab once docks stack)
    zox_setv(e4.x, Target, root);
    zox_setv(e4.x, NodegraphPreviewSeed, 666);
    make_list_pannable(world, e4.w);
    zox_add(e4.w, NodegraphView);
    nodegraph_window_preview(world, e4.x, root, 666);
    delay_event(world, &nodegraph_window_fill_delayed, e4.x, 0);
    return e4.x;
}

// opens on the clicked row's canvas (a player's CanvasLink can be another, i.e. a module build's fixture canvas)
void button_event_open_nodegraph(ecs* world, ClickEventData event) {
    const entity canvas = zox_get_parent_by_id(world, event.clicked, zox_id(Canvas));
    if (zox_valid(canvas) && zox_has(event.clicked, Target)) {
        spawn_nodegraph_window(world, canvas, zox_getv(event.clicked, Target));
    }
}
