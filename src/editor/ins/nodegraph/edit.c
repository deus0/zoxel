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
    const byte stacked = nodegraph_stacked(world, graph);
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

static byte nodegraph_change_execution(ecs* world, entity graph, entity from, entity to) {
    if (!zox_valid(from) || !zox_valid(to) || get_nodegraph_root(world, to) != graph ||
        get_nodegraph_root(world, from) != graph || !zox_has(to, Node) || from == to) {
        return 0;
    }
    if (from == graph) {
        return nodegraph_change_entry(world, graph, to);
    }
    if (!zox_has(from, Node) || nodegraph_terminal(world, from)) {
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
    if (nodegraph_stacked(world, graph)) {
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

static entity nodegraph_value_component(ecs* world, entity e) {
    NodegraphProperty value;
    return nodegraph_value_property(world, e, &value) ? value.component : 0;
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
    const entity local_type = nodegraph_value_component(world, input);
    const entity expected_value = local_type || !old ? local_type : nodegraph_value_component(world, old);
    const entity given_value = nodegraph_value_component(world, source);
    const char* expected = nodegraph_pin_info(world, input).type;
    const char* given = nodegraph_pin_info(world, source).type;
    // a sound node's input takes a number or a node's sound
    const byte signal = zox_has(graph, SoundGraph) && (zox_has(source, PinSound) || zox_has(source, FloatValue));
    if (!signal && (expected_value ? expected_value != given_value : expected && (!given || strcmp(expected, given)))) {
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

