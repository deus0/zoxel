// tst: nodegraph_view, a graph opened from the inspector: a panel per node and variable, a line per link, pannable
//  - a graph: start a, a branch b to c (NodeTrue) and d (NodeFalse), a variable "count"
//  - the inspector on the graph has an "open graph" row first; clicking it opens the nodegraph window
//  - 4 node panels (each targets its node) and 1 variable panel, 3 lines, the line to c green
//  - wider than its window: it zooms out to fit
//  - right dragging the view moves its panels; clicking b's panel inspects b
//  - saves tst/nodegraph_view.bmp once it's laid out, to look at
//  - run: bash bsh/tst.sh nodegraph_view
static entity zox_tst_nodegraph_view_graph, zox_tst_nodegraph_view_nodes[4];

entity zox_tst_nodegraph_view_open_row(ecs* world, entity canvas) {
    const entity inspector = get_canvas_inspector(world, canvas);
    const entity list = inspector ? get_editor_window_list(world, inspector) : 0;
    entity found = 0;
    if (list) {
        iter it = zox_children(world, list);
        while (zox_children_next(it)) {
            for (int i = 0; i < it.count; i++) {
                const entity e = it.entities[i];
                if (!found && zox_has(e, ClickEvent) && zox_getv(e, ClickEvent) == &button_event_open_nodegraph) {
                    found = e;
                }
            }
        }
    }
    return found;
}

// the view's panel targeting target
entity zox_tst_nodegraph_view_panel(ecs* world, entity list, entity target) {
    entity children[nodegraph_view_max * 4];
    const uint count = zox_get_children(world, list, children, nodegraph_view_max * 4);
    for (uint i = 0; i < count; i++) {
        const entity child = children[i];
        if (zox_has(child, Target) && zox_getv(child, Target) == target &&
            !zox_has(child, NodegraphValueField) && !zox_has(child, NodegraphMenuKind) &&
            !zox_has(child, Dropdown) && !zox_get_link(world, child, NodegraphPropertyLink)) {
            return child;
        }
    }
    return 0;
}

static byte zox_tst_nodegraph_view_ready(ecs* world) {
    static entity canvas, row, window, list, panel;
    static int step, frames;
    static int2 point, start;
    static int scroll_start;
    entity* n = zox_tst_nodegraph_view_nodes;
    zox_tst_progress(step);
    frames++;
    if (step == 0 && !zox_tst_ui_fixture_canvas(world)) {
        return 0;
    }
    switch (step) {
        case 0: {
            zox_tst_mouse_end();
            canvas = get_editor_canvas(world);
            const entity graph = spawn_nodegraph(world, 0, "tst_view_graph");
            zox_tst_nodegraph_view_graph = graph;
            const char* names[4] = { "start", "branch", "yes", "no" };
            for (int i = 0; i < 4; i++) {
                n[i] = spawn_node_leaf(world, prefab_node);
                set_ZoxName(world, n[i], names[i]);
            }
            new_link_single_node(world, graph, n[0]);
            new_link_single_node(world, n[0], n[1]);
            new_link_single_node(world, n[1], n[2]);
            new_link_single_node(world, n[1], n[3]);
            zox_add(n[2], NodeTrue);
            zox_add(n[3], NodeFalse);
            const entity count = spawn_node_variable(world, graph, "count");
            zox_setv(count, IntValue, 3);
            break;
        }
        case 1:
            if (frames == 1) {
                inspector_select_target(world, dbg_player, zox_tst_nodegraph_view_graph);
                return 0;
            }
            // which part's missing, named (CI stalled here once, 40s, unsaid which)
            row = zox_tst_nodegraph_view_open_row(world, canvas);
            if (!row) {
                const entity inspector = get_canvas_inspector(world, canvas);
                zox_tst_waiting = !inspector ? "the inspector (none on the canvas)" :
                    !get_editor_window_list(world, inspector) ? "the inspector's list" : "the inspector's open graph row";
                return 0;
            }
            zox_tst_waiting = "the open graph row's place on the screen";
            if (frames < 3 || !zox_tst_ui_pointer_position(world, canvas, row, &point)) {
                return 0;
            }
            zox_tst_mouse(point, 0);
            break;
        case 2:
            zox_tst_waiting = "the open graph row under the mouse";
            zox_tst_mouse(point, 0);
            if (zox_tst_mouse_target(world, dbg_player) != row) {
                return 0;
            }
            zox_tst_mouse(point, 1);
            break;
        case 3:
            zox_tst_waiting = "the nodegraph window";
            zox_tst_mouse(point, 0);
            window = get_canvas_nodegraph_window(world, canvas);
            list = window ? get_editor_window_list(world, window) : 0;
            if (!list && frames > 30) {
                // the click missed (its row moved as the inspector settled): find it and click again
                step = 1;
                frames = 0;
                return 0;
            }
            if (!list || frames < 4) {
                return 0;
            }
            break;
        case 4: {
            zox_tst_waiting = "the graph's panels laid out";
            // b: the middle column, in view
            // settled: the window fits and centres it a couple of frames after spawning its panels
            static zox_tst_ui_settle settle;
            panel = zox_tst_nodegraph_view_panel(world, list, n[1]);
            int2 middle;
            if (!panel || frames < 4 || zox_getv(list, ListZoom) == 1 || !zox_tst_ui_settled(world, canvas, panel, &settle) ||
                !zox_tst_ui_pointer_position(world, canvas, panel, &start) ||
                !zox_tst_ui_pointer_position(world, canvas, list, &middle)) {
                return 0;
            }
            entity children[64];
            const uint count = zox_get_children(world, list, children, 64);
            int panels = 0, variables = 0, lines = 0;
            byte green = 0;
            for (uint i = 0; i < count; i++) {
                if (zox_has(children[i], LayoutLinePoints)) {
                    lines++;
                    green |= color_equal(zox_getv(children[i], Color), color_green);
                } else if (zox_has(children[i], Target)) {
                    const entity target = zox_getv(children[i], Target);
                    panels += zox_has(target, Node);
                    variables += zox_has(target, NodeVariable);
                }
            }
            zox_tst_check(panels == 4, "[%i] node panels, not 4", panels);
            zox_tst_check(variables == 1, "[%i] variable panels, not 1", variables);
            zox_tst_check(lines > 8, "[%i] link segments, expected rounded Start and node edges", lines);
            zox_tst_check(green, "the link to the NodeTrue node isn't green");
            zox_tst_check(zox_has(list, ListPannable), "the view isn't pannable");
            zox_tst_check(zox_getv(list, ListZoom) < 1, "the graph's wider than its window, it didn't zoom out to fit");
            // to look at: tst/nodegraph_view.bmp
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("nodegraph_view.bmp"));
            scroll_start = zox_getv(list, ListScrollX);
            point = int2_add(middle, (int2) { 0, -30 });     // between panels: the view itself
            zox_tst_mouse_right(point, 1);
            break;
        }
        case 5:
            zox_tst_waiting = "the view grabbed";
            if (!zox_get_link(world, list, PanDraggerLink)) {
                zox_tst_mouse_right(point, 1);
                return 0;
            }
            zox_tst_mouse_right(int2_add(point, (int2) { 25, 0 }), 1);
            break;
        case 6: {
            zox_tst_waiting = "the panels to follow the drag";
            int2 at;
            zox_tst_mouse_right(int2_add(point, (int2) { 25, 0 }), 0);
            if (frames < 4 || !zox_tst_ui_pointer_position(world, canvas, panel, &at)) {
                return 0;
            }
            // the pan itself exactly (pan_view checks its layout to the pixel); on screen within 3, the panel's read
            //  position varied a few pixels between runs in the editor's module build
            zox_tst_check(zox_getv(list, ListScrollX) == scroll_start - 25, "dragged 25 right, its scroll went [%i] to [%i]",
                scroll_start, zox_getv(list, ListScrollX));
            zox_tst_check(abs(at.x - start.x - 25) <= 3, "dragged 25 right, b's panel moved [%i]", at.x - start.x);
            point = at;
            zox_tst_mouse(point, 0);
            break;
        }
        case 7:
            zox_tst_waiting = "b's panel under the mouse";
            zox_tst_mouse(point, 0);
            if (zox_tst_mouse_target(world, dbg_player) != panel) {
                return 0;
            }
            zox_tst_mouse(point, 1);
            break;
        default:
            zox_tst_waiting = "the inspector on the clicked node";
            zox_tst_mouse(point, 0);
            return zox_getv(get_canvas_inspector(world, canvas), Target) == n[1];
    }
    step++;
    frames = 0;
    return 0;
}

static void zox_tst_nodegraph_view_check(ecs* world) {
    zox_tst_mouse_end();
    if (zox_valid(zox_tst_nodegraph_view_graph)) {
        zox_delete(zox_tst_nodegraph_view_graph);
    }
}

// tst: nodegraph_layout, the graph view's layout (no window): each node once, a column a step from its start, long
//  chains wrap
//  - a chain of 10 from one start, the 2nd also branching to a side node: 11 nodes, the side one in column 2 under
//    the chain's 3rd
//  - the 9th (column 8) wraps: under the 1st's band, at the 1st's x
static byte zox_tst_nodegraph_layout_ready(ecs* world) {
    return zox_valid(prefab_node);
}

static void zox_tst_nodegraph_layout_check(ecs* world) {
    const entity graph = spawn_nodegraph(world, 0, "tst_layout");
    entity chain[10];
    entity previous = graph;
    for (int i = 0; i < 10; i++) {
        chain[i] = spawn_node_leaf(world, prefab_node);
        new_link_single_node(world, previous, chain[i]);
        previous = chain[i];
    }
    const entity side = spawn_node_leaf(world, prefab_node);
    new_link_single_node(world, chain[1], side);
    const entity wide = spawn_node_input_named(world, chain[0], zox_id(PinA), "a long input label", 0, 0);
    zox_setv(wide, Byte3Value, byte3_single(42));
    NodegraphViewNode nodes[16];
    const int count = get_nodegraph_view_nodes(world, graph, nodes, 16);
    zox_tst_check(count == 11, "[%i] nodes laid out, not 11", count);
    NodegraphViewNode first = { 0 }, ninth = { 0 }, second_column = { 0 }, side_node = { 0 };
    for (int i = 0; i < count; i++) {
        if (nodes[i].node == chain[0]) first = nodes[i];
        if (nodes[i].node == chain[8]) ninth = nodes[i];
        if (nodes[i].node == chain[2]) second_column = nodes[i];
        if (nodes[i].node == side) side_node = nodes[i];
    }
    zox_tst_check(first.column == 0 && ninth.column == 8, "the chain's columns are [%i] and [%i], not 0 and 8",
        first.column, ninth.column);
    zox_tst_check(side_node.column == 2 && side_node.row == second_column.row + 1,
        "the side node is at column [%i] row [%i], not under the chain's 3rd", side_node.column, side_node.row);
    NodegraphViewNode_array_d* collected = nodegraph_view_collect(world, graph);
    entity_array_d* variables = zox_children_collect(world, graph, zox_id(NodeVariable));
    const NodegraphViewLayout layout = nodegraph_view_measure(world, collected, variables, 0, 0);
    const NodegraphViewNode left = collected->data[nodegraph_view_index(collected, chain[0])];
    const NodegraphViewNode right = collected->data[nodegraph_view_index(collected, chain[1])];
    zox_tst_check(left.width > right.width && left.pin_width[0] > 0 && left.pin_width[1] == 0,
        "the node card did not measure its input column independently");
    const int2 a = nodegraph_layout_place(layout, first);
    const int2 b = nodegraph_layout_place(layout, ninth);
    zox_tst_check(a.x == b.x && b.y < a.y, "the 9th is at [%i %i], the 1st [%i %i]: it didn't wrap under it", b.x, b.y, a.x, a.y);
    const int2 bounds = nodegraph_view_capture_size(world, graph, 0);
    byte disjoint = 1, contained = 1;
    for (int i = 0; i < count; i++) {
        const int2 p = nodegraph_layout_place(layout, nodes[i]);
        const int width = collected->data[nodegraph_view_index(collected, nodes[i].node)].width;
        contained &= abs(p.x) * 2 + width <= bounds.x && abs(p.y) * 2 + layout.panel.y <= bounds.y;
        for (int j = i + 1; j < count; j++) {
            const int2 q = nodegraph_layout_place(layout, nodes[j]);
            const int other = collected->data[nodegraph_view_index(collected, nodes[j].node)].width;
            disjoint &= abs(p.x - q.x) * 2 >= width + other ||
                abs(p.y - q.y) >= layout.below + nodegraph_title_offset + layout.panel.y / 2;
        }
    }
    zox_tst_check(disjoint && contained, "measured graph rectangles overlap or exceed the canvas");
    NodegraphViewNode again[16];
    const int repeated = get_nodegraph_view_nodes(world, graph, again, 16);
    byte same = repeated == count;
    for (int i = 0; same && i < count; i++) {
        same = nodes[i].node == again[i].node && nodes[i].column == again[i].column && nodes[i].row == again[i].row;
    }
    zox_tst_check(same, "the same graph produced different placements");
    int2 points[6];
    nodegraph_execution_route(world, layout, left, right, points);
    const int2 next = nodegraph_layout_place(layout, right);
    zox_tst_check(points[0].x == a.x + left.width / 2 && points[0].y == a.y &&
        points[5].x == next.x - right.width / 2 && points[5].y == next.y,
        "execution wire endpoints missed their respective panels");
    const int2 input = nodegraph_pin_socket(left, a, 0, 0);
    const int2 output = nodegraph_pin_socket(left, a, 1, 0);
    zox_tst_check(input.x == a.x - left.width / 2 && output.x == a.x + left.width / 2 &&
        input.y == output.y && input.y < a.y, "typed sockets must be on their respective edges below execution");
    dispose_entity_array_d(variables);
    dispose_NodegraphViewNode_array_d(collected);
    zox_delete(graph);
}

static void zox_tst_nodegraph_format_check(ecs* world) {
    const entity variable = zox_new();
    zox_setv(variable, FloatValue, 0.00001234567f);
    char value[64];
    nodegraph_variable_value(world, variable, value, sizeof(value));
    const float original = zox_getv(variable, FloatValue);
    zox_setv(variable, FloatValue, 0);
    zox_tst_check(nodegraph_variable_parse(world, variable, value) && zox_getv(variable, FloatValue) == original,
        "small floating-point values lost precision");
    zox_tst_check(!nodegraph_variable_parse(world, variable, "nan") &&
        !nodegraph_variable_parse(world, variable, "12oops") && zox_getv(variable, FloatValue) == original,
        "invalid numeric input changed a value");
    zox_setv(variable, FloatValue, 0.8f);
    nodegraph_variable_value(world, variable, value, sizeof(value));
    zox_tst_check(!strcmp(value, "0.8") && nodegraph_variable_parse(world, variable, value) &&
        zox_getv(variable, FloatValue) == 0.8f, "a compact field changed its stored float");
    zox_remove(variable, FloatValue);
    zox_setv(variable, ColorValue, ((color) { 12, 86, 210, 99 }));
    nodegraph_variable_value(world, variable, value, sizeof(value));
    zox_tst_check(!strcmp(value, "12 86 210 99") && nodegraph_variable_parse(world, variable, "1 2 3 4") &&
        zox_getv(variable, ColorValue).a == 4, "RGBA value formatting did not round trip");
    zox_delete(variable);
}

static void zox_tst_nodegraph_pins_check(ecs* world) {
    const entity graph = spawn_nodegraph(world, 0, "pin test");
    const entity node = spawn_node_leaf(world, prefab_node);
    new_link_single_node(world, graph, node);
    const entity value = spawn_node_input_named(world, node, zox_id(PinA), "size", 0, 0);
    const entity output = spawn_node_output(world, node, zox_id(PinShape));
    zox_setv(value, Byte3Value, ((byte3) { 4, 2, 8 }));
    const entity variable = spawn_node_variable(world, graph, "dimensions");
    zox_setv(variable, Byte3Value, ((byte3) { 8, 8, 8 }));
    char label[224];
    NodegraphPinInfo info = nodegraph_pin_info(world, value);
    nodegraph_pin_label(world, value, info, label, sizeof(label));
    zox_tst_check(info.editable && !info.source && !strcmp(label, "size / Vec3 = 4 2 8"),
        "literal pin type or value unavailable");
    zox_tst_check(nodegraph_edit_value(world, value, "9 6 3") &&
        byte3_equals(zox_getv(value, Byte3Value), (byte3) { 9, 6, 3 }) &&
        !nodegraph_edit_value(world, value, "999 6 3"), "literal pin edit did not validate its type");
    nodegraph_wire(world, value, variable);
    info = nodegraph_pin_info(world, value);
    nodegraph_pin_label(world, value, info, label, sizeof(label));
    zox_tst_check(info.source == variable && !info.editable && !strcmp(label, "size / Vec3 <- dimensions") &&
        !nodegraph_edit_value(world, value, "1 1 1"), "wired pin did not show or protect its source");
    const entity wrong = spawn_node_variable(world, graph, "scalar");
    zox_setv(wrong, IntValue, 3);
    zox_tst_check(!nodegraph_wire(world, value, wrong) && zox_get_link(world, value, VariableLink) == variable,
        "an incompatible value replaced a valid connection");
    zox_tst_check(nodegraph_wire(world, value, 0) && !zox_get_link(world, value, VariableLink) &&
        byte3_equals(zox_getv(value, Byte3Value), (byte3) { 9, 6, 3 }) && nodegraph_wire(world, value, variable),
        "disconnecting or reconnecting a pin lost its local value");
    const NodegraphPinInfo result = nodegraph_pin_info(world, output);
    zox_tst_check(!result.editable && result.type && !strcmp(result.type, "Shape") &&
        !color_equal(info.tint, result.tint), "typed output or pin color missing");
    entity_array_d* inputs = zox_children_collect(world, node, zox_id(NodeInput));
    entity_array_d* outputs = zox_children_collect(world, node, zox_id(NodeOutput));
    zox_tst_check(inputs->size == 1 && outputs->size == 1, "pin authoring altered the node's input or output set");
    dispose_entity_array_d(inputs);
    dispose_entity_array_d(outputs);
    zox_delete(graph);
}

static void zox_tst_nodegraph_entries_check(ecs* world) {
    const entity graph = spawn_nodegraph(world, 0, "multiple entries");
    const entity first = spawn_node_leaf(world, prefab_node);
    const entity second = spawn_node_leaf(world, prefab_node);
    zox_set_parent_non_fragment(world, first, graph);
    zox_set_parent_non_fragment(world, second, graph);
    zox_tst_check(nodegraph_change_entry(world, graph, first) && nodegraph_change_entry(world, graph, second) &&
        zox_get_links_count(world, graph, NodeLink) == 2, "a process graph lost an entry");
    zox_tst_check(nodegraph_change_entry(world, graph, second) && zox_get_parent(world, second) == graph &&
        nodegraph_change_execution(world, graph, first, second) &&
        !nodegraph_change_execution(world, graph, second, first),
        "disconnecting or joining an entry failed, or a cycle was accepted");
    const entity model = spawn_model_graph_new(world, "single entry");
    const entity colors = spawn_node_model_colors(world, color_white, 2);
    const entity end = spawn_node_model_end(world);
    zox_set_parent_non_fragment(world, colors, model);
    zox_set_parent_non_fragment(world, end, model);
    zox_tst_check(nodegraph_change_entry(world, model, colors) && nodegraph_change_execution(world, model, colors, end) &&
        nodegraph_change_entry(world, model, end) && zox_get_links_count(world, model, NodeLink) == 1 &&
        zox_get_link(world, model, NodeLink) == end && !zox_get_link(world, colors, NodeLink) &&
        zox_get_parent(world, colors) == model, "the replacement entry did not preserve graph ownership");
    zox_tst_check(model_nodegraph_edit_property(world, colors, zox_id(NodeColors), "3") == 2 &&
        model_nodegraph_edit_property(world, colors, zox_id(NodeColors), "3") == 1 &&
        !model_nodegraph_edit_property(world, colors, zox_id(NodeColors), "256") && zox_getv(colors, NodeColors) == 3,
        "property validation or change detection failed");
    zox_setv(end, NodegraphPlace, ((int2) { 167, -52 }));
    const entity copy = clone_nodegraph_for_preview(world, model, 0);
    const entity copied_end = zox_get_link(world, copy, NodeLink);
    zox_tst_check(copied_end && copied_end != end && zox_get_parent(world, copied_end) == copy &&
        zox_get_link(world, copied_end, NodePreviewOriginalLink) == end &&
        int2_equals(zox_getv(copied_end, NodegraphPlace), (int2) { 167, -52 }),
        "preview cloning lost its entry, authored placement or snapshot identity");
    zox_delete(copy);
    zox_delete(model);
    zox_delete(graph);
}

static byte zox_tst_nodegraph_regeneration_ready(ecs* world) {
    static int step;
    static entity window, graph, node, end, before, before_copy;
    static double began, edits_ms;
    zox_tst_progress(step);
    if (!step) {
        const entity canvas = zox_tst_ui_fixture_canvas(world);
        if (!canvas) {
            return 0;
        }
        zox_tst_mouse_end();
        node = spawn_node_model_colors(world, color_white, 2);
        end = spawn_node_model_end(world);
        new_link_single_node(world, node, end);
        graph = spawn_model_graph(world, 0, "preview edits", node);
        window = spawn_nodegraph_window(world, canvas, graph);
        step++;
        return 0;
    }
    const entity preview = zox_get_link(world, window, NodegraphPreviewLink);
    const entity copy = zox_get_link(world, window, NodegraphPreviewGraphLink);
    zox_tst_waiting = step == 1 ? "the initial preview" : "the edited preview and its final snapshot";
    if (step == 1) {
        if (!preview || !copy || !zox_get_link(world, preview, TextureLink)) {
            return 0;
        }
        before = preview;
        before_copy = copy;
        began = get_time_ms();
        nodegraph_commit_value(world, window, node, zox_id(NodeColors), "3");
        nodegraph_commit_value(world, window, node, zox_id(NodeColors), "4");
        edits_ms = get_time_ms() - began;
        const entity copied = zox_get_link(world, copy, NodeLink);
        zox_tst_check(zox_getv(node, NodeColors) == 4 && zox_getv(copied, NodeColors) == 2 &&
            zox_valid(before) && zox_getv(window, NodegraphPreviewPending),
            "the edit changed the active run or did not queue its replacement");
        step++;
        return 0;
    }
    const entity list = get_editor_window_list(world, window);
    if (step == 2) {
        if (preview == before || !preview || !copy || !zox_get_link(world, preview, TextureLink)) {
            return 0;
        }
        entity start = 0;
        iter children = zox_children(world, list);
        while (zox_children_next(children)) {
            for (int i = 0; i < children.count; i++) {
                const entity child = children.entities[i];
                if (zox_has(child, ClickEvent) && zox_getv(child, ClickEvent) == &button_event_nodegraph_start) {
                    start = child;
                }
            }
        }
        if (!start) {
            return 0;
        }
        zox_tst_check(!zox_valid(before) && !zox_valid(before_copy) &&
            zox_getv(zox_get_link(world, copy, NodeLink), NodeColors) == 4 && find_node_snapshot(world, preview, node),
            "the replacement run did not bake the latest edit for the authored node");
        zox_log("nodegraph two edits %.3f ms, preview refreshed in %.1f ms", edits_ms, get_time_ms() - began);
        on_element_clicked(world, dbg_player, start);
        step++;
        return 0;
    }
    if (step == 3) {
        zox_tst_waiting = "Start's selected output and the End input socket";
        if (zox_get_link(world, window, NodegraphSourceLink) != graph) {
            return 0;
        }
        iter children = zox_children(world, list);
        while (zox_children_next(children)) {
            for (int i = 0; i < children.count; i++) {
                const entity socket = children.entities[i];
                if (zox_get_link(world, socket, NodegraphSocketLink) == end &&
                    !zox_has(socket, NodegraphExecOutput)) {
                    zox_children_end(children);
                    on_element_clicked(world, dbg_player, socket);
                    step++;
                    return 0;
                }
            }
        }
        return 0;
    }
    zox_tst_waiting = "End connected to Start";
    if (zox_get_link(world, graph, NodeLink) != end) {
        return 0;
    }
    zox_tst_check(zox_get_links_count(world, graph, NodeLink) == 1 && zox_get_parent(world, node) == graph &&
        !zox_get_link(world, node, NodeLink), "the Start socket changed execution ownership incorrectly");
    zox_delete(window);
    zox_delete(graph);
    return 1;
}

// tst: nodegraph_edit, a graph edited in the view: a right click's menu creates a node, clicks wire its output to a
//  node's input, as a model graph's create shape node is wired to a fill (a test kind: no models in this build)
//  - a graph of one node, "start", with an input "in"; a kind "tst source" registered (a node with an output "out")
//  - right click the view (released without dragging): its create menu; click "+ tst source": a node in the graph,
//    not linked, shown before the start
//  - click its "out" pin (the source, outlined), then start's "in" pin: wired, the new node now the graph's start,
//    running before start (so its output's made when start reads it)
//  - saves tst/nodegraph_edit.bmp to look at
static entity zox_tst_nodegraph_edit_graph, zox_tst_nodegraph_edit_start;

static entity zox_tst_nodegraph_edit_source(ecs* world) {
    const entity e = spawn_node_leaf(world, prefab_node);
    set_ZoxName(world, e, "source");
    spawn_node_output(world, e, zox_id(PinOut));
    return e;
}

// clicks e by the fake mouse over a few frames: 1 once clicked
byte zox_tst_nodegraph_edit_click(ecs* world, entity canvas, entity e, int* phase) {
    int2 point;
    if (!e || !zox_tst_ui_pointer_position(world, canvas, e, &point)) {
        return 0;
    }
    if (*phase == 0) {
        zox_tst_mouse(point, 0);
        if (zox_tst_mouse_target(world, dbg_player) == e) {
            *phase = 1;
        }
        return 0;
    }
    if (*phase == 1) {
        zox_tst_mouse(point, 1);
        *phase = 2;
        return 0;
    }
    const entity pointer = zox_tst_mouse_pointer(world, dbg_player);
    if (zox_tst_mouse_target(world, dbg_player) != e) {
        zox_tst_mouse(point, 0);
        *phase = 0;
        return 0;
    }
    if (!pointer || zox_getv(pointer, ClickingEntity) != e) {
        return 0;
    }
    zox_tst_mouse(point, 0);
    *phase = 0;
    return 1;
}

// the view's menu item for an action (NodegraphMenuKind)
static entity zox_tst_nodegraph_edit_item_kind(ecs* world, entity list, byte kind) {
    entity children[nodegraph_view_max * 2];
    const uint count = zox_get_children(world, list, children, nodegraph_view_max * 2);
    for (uint i = 0; i < count; i++) {
        if (zox_has(children[i], NodegraphMenuKind) && zox_getv(children[i], NodegraphMenuKind) == kind) {
            return children[i];
        }
    }
    return 0;
}

// the view's menu item for the kind named name
entity zox_tst_nodegraph_edit_item(ecs* world, entity list, const char* name) {
    entity children[nodegraph_view_max * 2];
    const uint count = zox_get_children(world, list, children, nodegraph_view_max * 2);
    for (uint i = 0; i < count; i++) {
        if (zox_has(children[i], NodegraphMenuKind)) {
            const byte kind = zox_getv(children[i], NodegraphMenuKind);
            if (kind && kind <= node_kinds_count && !strcmp(node_kinds[kind - 1].name, name)) {
                return children[i];
            }
        }
    }
    return 0;
}

static byte zox_tst_nodegraph_edit_ready(ecs* world) {
    static entity canvas, window, list, source, out, in;
    static int step, frames, phase;
    static int2 empty;
    zox_tst_progress(step);
    frames++;
    if (step == 0 && !zox_tst_ui_fixture_canvas(world)) {
        return 0;
    }
    switch (step) {
        case 0: {
            canvas = get_editor_canvas(world);
            add_node_kind("tst source", zox_tst_nodegraph_edit_source);     // this test's only: not in a game's menu
            zox_tst_nodegraph_edit_graph = spawn_nodegraph(world, 0, "tst_edit_graph");
            zox_tst_nodegraph_edit_start = spawn_node_leaf(world, prefab_node);
            set_ZoxName(world, zox_tst_nodegraph_edit_start, "start");
            new_link_single_node(world, zox_tst_nodegraph_edit_graph, zox_tst_nodegraph_edit_start);
            in = spawn_node_input(world, zox_tst_nodegraph_edit_start, zox_id(PinIn), 0, 0);
            window = spawn_nodegraph_window(world, canvas, zox_tst_nodegraph_edit_graph);
            break;
        }
        case 1:
            zox_tst_waiting = "the view laid out";
            list = window ? get_editor_window_list(world, window) : 0;
            if (!list || frames < 6 || !zox_tst_ui_pointer_position(world, canvas, list, &empty)) {
                return 0;
            }
            empty = int2_add(empty, (int2) { 0, -50 });     // below start: the view itself
            zox_tst_mouse_right(empty, 1);
            break;
        case 2:
            zox_tst_waiting = "the right press on the view";
            zox_tst_mouse_right(empty, 1);
            if (!zox_get_link(world, list, PanDraggerLink)) {
                return 0;
            }
            zox_tst_mouse_right(empty, 0);
            break;
        case 3:
            zox_tst_waiting = "its create menu";
            zox_tst_mouse_right(empty, 0);
            if (frames < 8 || !zox_tst_nodegraph_edit_click(world, canvas,
                zox_tst_nodegraph_edit_item(world, list, "tst source"), &phase)) {
                return 0;
            }
            break;
        case 4: {
            zox_tst_waiting = "the created node and its out pin";
            entity created[4];
            source = 0;
            const uint count = zox_get_children_by_id(world, zox_tst_nodegraph_edit_graph, created, 4, zox_id(Node));
            for (uint i = 0; i < count; i++) {
                source = created[i] != zox_tst_nodegraph_edit_start ? created[i] : source;
            }
            out = source ? find_node_pin(world, source, zox_id(NodeOutput), zox_id(PinOut)) : 0;
            // each edit redraws the view a frame on, then places it: a click across a redraw is lost
            if (!out || frames < 8 || !zox_tst_nodegraph_edit_click(world, canvas,
                zox_tst_nodegraph_view_panel(world, list, out), &phase)) {
                return 0;
            }
            zox_tst_check(zox_get_link(world, zox_tst_nodegraph_edit_graph, NodeLink) == zox_tst_nodegraph_edit_start,
                "creating a node changed the graph's start");
            break;
        }
        case 5:
            zox_tst_waiting = "out chosen, then start's in clicked";
            if (zox_get_link(world, in, VariableLink) == out) {
                zox_tst_mouse_end();
                break;
            }
            if (zox_get_link(world, window, NodegraphSourceLink) != out || frames < 8 ||
                !zox_tst_nodegraph_edit_click(world, canvas, zox_tst_nodegraph_view_panel(world, list, in), &phase)) {
                return 0;
            }
            break;
        case 6:
            zox_tst_waiting = "the wire";
            if (zox_get_link(world, in, VariableLink) != out || frames < 4) {
                return 0;
            }
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("nodegraph_edit.bmp"));
            break;
        default: {
            zox_tst_waiting = "the screenshot";
            if (zox_screenshot_request[0]) {
                return 0;
            }
            const byte ordered = zox_get_link(world, zox_tst_nodegraph_edit_graph, NodeLink) == source &&
                zox_get_link(world, source, NodeLink) == zox_tst_nodegraph_edit_start;
            zox_tst_check(ordered, "the wired node didn't go in before start");
            zox_tst_check(!zox_get_link(world, window, NodegraphSourceLink), "the source stayed chosen after wiring");
            if (!ordered) {
                return 1;
            }
            NodegraphViewNode_array_d* nodes = nodegraph_view_collect(world, zox_tst_nodegraph_edit_graph);
            entity_array_d* variables = zox_children_collect(world, zox_tst_nodegraph_edit_graph, zox_id(NodeVariable));
            const NodegraphViewLayout layout = nodegraph_view_measure(world, nodes, variables, 0, window);
            const NodegraphViewNode from = nodes->data[nodegraph_view_index(nodes, source)];
            const NodegraphViewNode to = nodes->data[nodegraph_view_index(nodes, zox_tst_nodegraph_edit_start)];
            const int2 output = nodegraph_pin_socket(from, nodegraph_node_position(world, layout, from), 1, 0);
            const int2 input = nodegraph_pin_socket(to, nodegraph_node_position(world, layout, to), 0, 0);
            byte output_wired = 0, input_wired = 0;
            iter lines = zox_children(world, list);
            while (zox_children_next(lines)) {
                for (int i = 0; i < lines.count; i++) {
                    const entity line = lines.entities[i];
                    if (zox_has(line, LayoutLinePoints) && zox_has(line, PanBase)) {
                        const int4 points = zox_getv(line, PanBase);
                        output_wired |= points.x == output.x && points.y == output.y;
                        input_wired |= points.z == input.x && points.w == input.y;
                    }
                }
            }
            zox_tst_check(input_wired && output_wired, "the data wire did not reach both typed sockets");
            dispose_entity_array_d(variables);
            dispose_NodegraphViewNode_array_d(nodes);
            return 1;
        }
    }
    step++;
    frames = 0;
    return 0;
}

static void zox_tst_nodegraph_edit_check(ecs* world) {
    zox_tst_mouse_end();
    if (zox_valid(zox_tst_nodegraph_edit_graph)) {
        zox_delete(zox_tst_nodegraph_edit_graph);
    }
}

// tst: nodegraph_values, a variable's value typed in, and a node deleted from its right click menu
//  - a graph: a start node, a variable "box" 8 8 8
//  - click box's panel: its value field under it, "8 8 8"; "4 5 6" typed and Enter: box is 4 5 6
//  - right click start's panel: one item, "delete start"; clicked: start gone, the graph without a start
static entity zox_tst_nodegraph_values_graph;

entity zox_tst_nodegraph_values_field(ecs* world, entity list, entity target) {
    entity children[nodegraph_view_max * 2];
    const uint count = zox_get_children(world, list, children, nodegraph_view_max * 2);
    for (uint i = 0; i < count; i++) {
        if (zox_has(children[i], NodegraphValueField) && zox_getv(children[i], Target) == target) {
            return children[i];
        }
    }
    return 0;
}

static byte zox_tst_nodegraph_values_ready(ecs* world) {
    static entity canvas, window, list, start, box, literal, field;
    static int step, frames, phase;
    static int2 point;
    zox_tst_progress(step);
    frames++;
    if (step == 0 && !zox_tst_ui_fixture_canvas(world)) {
        return 0;
    }
    switch (step) {
        case 0:
            canvas = get_editor_canvas(world);
            zox_tst_nodegraph_values_graph = spawn_nodegraph(world, 0, "tst_values_graph");
            start = spawn_node_leaf(world, prefab_node);
            set_ZoxName(world, start, "start");
            new_link_single_node(world, zox_tst_nodegraph_values_graph, start);
            box = spawn_node_variable(world, zox_tst_nodegraph_values_graph, "box");
            zox_setv(box, Byte3Value, byte3_single(8));
            literal = spawn_node_input(world, start, zox_id(PinA), 0, 0);
            zox_setv(literal, IntValue, 12);
            window = spawn_nodegraph_window(world, canvas, zox_tst_nodegraph_values_graph);
            break;
        case 1:
            zox_tst_waiting = "box's panel clicked";
            list = window ? get_editor_window_list(world, window) : 0;
            if (!list || frames < 8 || !zox_tst_nodegraph_edit_click(world, canvas,
                zox_tst_nodegraph_view_panel(world, list, box), &phase)) {
                return 0;
            }
            break;
        case 2:
            zox_tst_waiting = "box's value field";
            field = zox_tst_nodegraph_values_field(world, list, box);
            if (!field || frames < 8) {
                return 0;
            }
            {
                char* text = input_field_value(world, field);
                zox_tst_check(!strcmp(text, "8 8 8"), "box's value field reads [%s], not [8 8 8]", text);
                free(text);
            }
            input_field_set_focus(world, field);
            input_field_set_value(world, field, "4 5 6");
            zox_add(field, TextInputSubmitted);
            break;
        case 3:
            zox_tst_waiting = "box set by its field";
            field = zox_tst_nodegraph_values_field(world, list, literal);
            if (frames < 8 || !field || !byte3_equals(zox_getv(box, Byte3Value), (byte3) { 4, 5, 6 })) {
                return 0;
            }
            {
                char* text = input_field_value(world, field);
                zox_tst_check(!strcmp(text, "12"), "the local pin field reads [%s], not [12]", text);
                free(text);
            }
            input_field_set_focus(world, field);
            input_field_set_value(world, field, "34");
            zox_add(field, TextInputSubmitted);
            break;
        case 4: {
            zox_tst_waiting = "the local pin edit and the start panel";
            const entity panel = zox_tst_nodegraph_view_panel(world, list, start);
            if (frames < 8 || zox_getv(literal, IntValue) != 34 || !panel ||
                !zox_tst_ui_pointer_position(world, canvas, panel, &point)) {
                return 0;
            }
            zox_tst_mouse_right(point, 1);
            break;
        }
        case 5:
            zox_tst_waiting = "the right press on start";
            zox_tst_mouse_right(point, 1);
            if (!zox_get_link(world, list, PanDraggerLink)) {
                return 0;
            }
            zox_tst_mouse_right(point, 0);
            break;
        case 6: {
            zox_tst_waiting = "its delete item clicked";
            zox_tst_mouse_right(point, 0);
            entity item = 0;
            entity children[nodegraph_view_max * 2];
            const uint count = zox_get_children(world, list, children, nodegraph_view_max * 2);
            for (uint i = 0; i < count; i++) {
                if (zox_has(children[i], NodegraphMenuKind) && zox_getv(children[i], NodegraphMenuKind) == nodegraph_menu_delete) {
                    item = children[i];
                }
            }
            if (frames < 8 || !zox_tst_nodegraph_edit_click(world, canvas, item, &phase)) {
                return 0;
            }
            zox_tst_check(zox_getv(item, Target) == start, "the delete item isn't start's");
            break;
        }
        default:
            zox_tst_waiting = "start deleted";
            if (zox_valid(start)) {
                return 0;
            }
            zox_tst_check(!zox_get_link(world, zox_tst_nodegraph_values_graph, NodeLink), "the graph still has a start");
            zox_tst_check(zox_valid(box), "deleting start deleted the variable");
            return 1;
    }
    step++;
    frames = 0;
    return 0;
}

static void zox_tst_nodegraph_values_check(ecs* world) {
    zox_tst_mouse_end();
    if (zox_valid(zox_tst_nodegraph_values_graph)) {
        zox_delete(zox_tst_nodegraph_values_graph);
    }
}

// tst: nodegraph_save, the view's menu saves its graph to res/graphs/<name>.graph and opens the saved one
//  - a graph "tst_menu_save" of one node "start" with a variable "box" 3 3 3: "save graph" writes its file,
//    "open saved" shows a new window on a loaded graph of the same name, its start and box 3 3 3
static entity zox_tst_nodegraph_save_graph;

static byte zox_tst_nodegraph_save_ready(ecs* world) {
    static entity canvas, window, list;
    static int step, frames;
    zox_tst_progress(step);
    frames++;
    if (step == 0 && !zox_tst_ui_fixture_canvas(world)) {
        return 0;
    }
    switch (step) {
        case 0: {
            canvas = get_editor_canvas(world);
            zox_tst_nodegraph_save_graph = spawn_nodegraph(world, 0, "tst_menu_save");
            const entity start = spawn_node_leaf(world, prefab_node);
            set_ZoxName(world, start, "start");
            zox_setv(start, NodegraphPlace, ((int2) { 75, 16 }));
            new_link_single_node(world, zox_tst_nodegraph_save_graph, start);
            const entity box = spawn_node_variable(world, zox_tst_nodegraph_save_graph, "box");
            zox_setv(box, Byte3Value, byte3_single(3));
            spawn_node_input(world, start, zox_id(PinSize), box, 0);
            const entity local = spawn_node_input(world, start, zox_id(PinA), 0, 0);
            zox_setv(local, IntValue, 7);
            spawn_node_output(world, start, zox_id(PinShape));
            char* path = nodegraph_file(world, zox_tst_nodegraph_save_graph);
            remove(path);
            free(path);
            window = spawn_nodegraph_window(world, canvas, zox_tst_nodegraph_save_graph);
            break;
        }
        case 1: {
            zox_tst_waiting = "save graph clicked";
            list = window ? get_editor_window_list(world, window) : 0;
            if (!list || frames < 8) {
                return 0;
            }
            nodegraph_view_menu(world, list, dbg_player, (int2) { 0, -200 });
            step++;
            frames = 0;
            return 0;
        }
        case 2: {
            const entity item = zox_tst_nodegraph_edit_item_kind(world, list, nodegraph_menu_save);
            if (!item || frames < 3) {
                return 0;
            }
            on_element_clicked(world, dbg_player, item);
            break;
        }
        case 3: {
            zox_tst_waiting = "its file written";
            char* path = nodegraph_file(world, zox_tst_nodegraph_save_graph);
            FILE* file = fopen(path, "r");
            free(path);
            if (!file || frames < 3) {
                if (file) {
                    fclose(file);
                }
                return 0;
            }
            fclose(file);
            nodegraph_view_menu(world, list, dbg_player, (int2) { 0, -200 });
            break;
        }
        case 4: {
            zox_tst_waiting = "open saved clicked";
            const entity item = zox_tst_nodegraph_edit_item_kind(world, list, nodegraph_menu_open);
            if (!item || frames < 3) {
                return 0;
            }
            on_element_clicked(world, dbg_player, item);
            break;
        }
        case 5: {
            zox_tst_waiting = "a new window on the loaded graph";
            const entity now = get_canvas_nodegraph_window(world, canvas);
            const entity loaded = now ? zox_getv(now, Target) : 0;
            if (!loaded || loaded == zox_tst_nodegraph_save_graph || frames < 4) {
                return 0;
            }
            const entity start = zox_get_link(world, loaded, NodeLink);
            const entity box = find_node_variable(world, loaded, "box");
            zox_tst_check(start && !strcmp(zox_get(start, ZoxName)->value, "start"), "the loaded graph doesn't start at start");
            zox_tst_check(start && zox_has(start, NodegraphPlace) &&
                int2_equals(zox_getv(start, NodegraphPlace), (int2) { 75, 16 }), "the attached node lost its saved place");
            zox_tst_check(box && byte3_equals(zox_getv(box, Byte3Value), byte3_single(3)), "the loaded box isn't 3 3 3");
            const entity linked = find_node_pin(world, start, zox_id(NodeInput), zox_id(PinSize));
            const entity local = find_node_pin(world, start, zox_id(NodeInput), zox_id(PinA));
            zox_tst_check(linked && zox_get_link(world, linked, VariableLink) == box &&
                local && zox_getv(local, IntValue) == 7 &&
                find_node_pin(world, start, zox_id(NodeOutput), zox_id(PinShape)),
                "the saved input links, local values or output direction did not round trip");
            zox_tst_check(!strcmp(zox_get(loaded, ZoxName)->value, "tst_menu_save"), "the loaded graph isn't named tst_menu_save");
            const char* cli_graph = getenv("zox_tst_cli_graph");
            if (!cli_graph || !*cli_graph) return 1;
            const entity imported = load_nodegraph(world, 0, cli_graph);
            const entity model_graph = ecs_lookup(world, "models.ModelGraph");
            const byte valid = imported && zox_has(imported, NodeGraph) &&
                (!model_graph || zox_has_id(imported, model_graph));
            zox_tst_check(valid, "CLI export must load as a nodegraph");
            if (!valid) return 1;
            window = spawn_nodegraph_window(world, canvas, imported);
            zox_tst_check(window && zox_getv(window, Target) == imported, "editor window must target the CLI graph");
            break;
        }
        default: {
            zox_tst_waiting = "the CLI graph's node list";
            if (frames < 4) return 0;
            const entity imported = window ? zox_getv(window, Target) : 0;
            const entity start = imported ? zox_get_link(world, imported, NodeLink) : 0;
            zox_tst_check(window && get_editor_window_list(world, window) && start,
                "editor must show the CLI graph and retain its start node");
            return 1;
        }
    }
    step++;
    frames = 0;
    return 0;
}

static void zox_tst_nodegraph_save_check(ecs* world) {
    char* path = nodegraph_file(world, zox_tst_nodegraph_save_graph);
    remove(path);
    free(path);
    if (zox_valid(zox_tst_nodegraph_save_graph)) {
        zox_delete(zox_tst_nodegraph_save_graph);
    }
}

// tst: graph_files, a graph saved from its hierarchy row's right click menu, opened again from Files
//  - a graph "tst_graph_files" with a variable "box" 4 4 4, selected (editor_select: the hierarchy opened, its row in
//    view): its row right clicked, the menu's "save graph" writes res/graphs/tst_graph_files.graph
//  - Files at res/graphs, the file's row clicked: a loaded graph of that name (box 4 4 4) opened and selected
static entity zox_tst_graph_files_graph;

static entity zox_tst_graph_files_row(ecs* world, entity list, entity target, const char* path) {
    entity rows[UINT8_MAX + 1];
    const int count = list ? get_list_children_ordered(world, list, rows, UINT8_MAX + 1) : 0;
    for (int i = 0; i < count; i++) {
        if ((target && zox_get_link(world, rows[i], RowTargetLink) == target) ||
            (path && zox_has(rows[i], FolderPath) && !strcmp(zox_get(rows[i], FolderPath)->value, path))) {
            return rows[i];
        }
    }
    return 0;
}

static byte zox_tst_graph_files_ready(ecs* world) {
    static entity canvas, menu;
    static int step, frames;
    zox_tst_progress(step);
    frames++;
    if (step == 0 && !zox_tst_ui_fixture_canvas(world)) {
        return 0;
    }
    char* path = zox_valid(zox_tst_graph_files_graph) ? nodegraph_file(world, zox_tst_graph_files_graph) : NULL;
    byte done = 0;
    switch (step) {
        case 0: {
            canvas = get_editor_canvas(world);
            zox_tst_graph_files_graph = spawn_nodegraph(world, 0, "tst_graph_files");
            const entity box = spawn_node_variable(world, zox_tst_graph_files_graph, "box");
            zox_setv(box, Byte3Value, byte3_single(4));
            editor_select(world, dbg_player, canvas, zox_tst_graph_files_graph);
            break;
        }
        case 1: {
            zox_tst_waiting = "the graph's hierarchy row";
            const entity hierarchy = zox_get_child_by_id(world, canvas, zox_id(HierarchyUI));
            const entity list = zox_valid(hierarchy) ? get_editor_window_list(world, hierarchy) : 0;
            const entity row = zox_tst_graph_files_row(world, list, zox_tst_graph_files_graph, NULL);
            if (!row || frames < 3) {
                free(path);
                return 0;
            }
            remove(path);
            zox_defer_begin();
            on_element_right_pressed(world, dbg_player, row);
            zox_defer_end();
            break;
        }
        case 2: {
            zox_tst_waiting = "its context menu";
            menu = 0;
            entity children[256];
            const uint count = zox_get_children(world, canvas, children, 256);
            for (uint i = 0; i < count; i++) {
                menu = zox_has(children[i], ContextMenu) ? children[i] : menu;
            }
            if (!menu || !item_list_is_open(world, menu)) {
                free(path);
                return 0;
            }
            zox_tst_check(context_menu_target(world, item_list_item_at(world, menu, 1)) == zox_tst_graph_files_graph,
                "the row's menu isn't for its graph");
            zox_defer_begin();
            on_element_clicked(world, dbg_player, item_list_item_at(world, menu, 1));   // save graph
            zox_defer_end();
            break;
        }
        case 3: {
            zox_tst_waiting = "its file written";
            FILE* file = fopen(path, "r");
            if (!file) {
                free(path);
                return 0;
            }
            fclose(file);
            toggle_files(world, zox_key_n);
            break;
        }
        case 4: {
            zox_tst_waiting = "Files open";
            const entity files = zox_get_child_by_id(world, canvas, zox_id(FileWindowUI));
            const entity list = zox_valid(files) ? get_editor_window_list(world, files) : 0;
            if (!list) {
                free(path);
                return 0;
            }
            char* folder = join_paths(resources_path, "graphs");
            set_FolderPath(world, files, folder);
            free(folder);
            zox_add(list, Dirty);
            break;
        }
        case 5: {
            zox_tst_waiting = "the graph's file row in Files";
            const entity files = zox_get_child_by_id(world, canvas, zox_id(FileWindowUI));
            const entity row = zox_tst_graph_files_row(world, get_editor_window_list(world, files), 0, path);
            if (!row) {
                free(path);
                return 0;
            }
            zox_defer_begin();
            on_element_clicked(world, dbg_player, row);
            zox_defer_end();
            break;
        }
        default: {
            zox_tst_waiting = "the loaded graph opened and selected";
            const entity window = get_canvas_nodegraph_window(world, canvas);
            const entity loaded = window ? zox_getv(window, Target) : 0;
            const entity inspector = get_canvas_inspector(world, canvas);
            if (!loaded || loaded == zox_tst_graph_files_graph || !inspector || zox_getv(inspector, Target) != loaded) {
                free(path);
                return 0;
            }
            const entity box = find_node_variable(world, loaded, "box");
            zox_tst_check(!strcmp(zox_get(loaded, ZoxName)->value, "tst_graph_files"), "the loaded graph's name");
            zox_tst_check(box && byte3_equals(zox_getv(box, Byte3Value), byte3_single(4)), "the loaded box isn't 4 4 4");
            done = 1;
        }
    }
    free(path);
    if (!done) {
        step++;
        frames = 0;
    }
    return done;
}

static void zox_tst_graph_files_check(ecs* world) {
    if (zox_valid(zox_tst_graph_files_graph)) {
        char* path = nodegraph_file(world, zox_tst_graph_files_graph);
        remove(path);
        free(path);
    }
}
