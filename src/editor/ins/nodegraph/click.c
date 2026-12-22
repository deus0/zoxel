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

