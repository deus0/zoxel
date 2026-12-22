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

