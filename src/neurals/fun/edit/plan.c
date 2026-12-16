typedef struct {
    int2 incoming;
    int owner;
} neural_edit_node;

typedef struct {
    neural_group group;
    int first;
} neural_edit_group;

typedef struct {
    neural_connection connection;
    float trace;
    byte plastic;
} neural_edit_edge;

typedef struct {
    neural_edit_node* nodes;
    neural_edit_group* groups;
    neural_edit_edge* edges;
    int node_count;
    int group_count;
    int edge_count;
} neural_edit_graph;

static void neural_free_edit_graph(neural_edit_graph graph) {
    zox_free(graph.nodes);
    zox_free(graph.groups);
    zox_free(graph.edges);
}

static int neural_connection_count(ecs* world, entity brain) {
    int count = zox_get(brain, NeuralConnections)->length;
    const ordered_children children = zox_get_ordered_children(world, brain);
    for (int i = 0; i < children.length; i++) {
        const NeuralConnections* edges = zox_get(children.value[i], NeuralConnections);
        if (edges) {
            count += edges->length;
        }
    }
    return count;
}

static byte neural_read_edit_graph(ecs* world, entity brain, neural_edit_graph* graph) {
    const ordered_children children = zox_get_ordered_children(world, brain);
    graph->node_count = zox_get(brain, NeuralSignals)->length;
    graph->edge_count = neural_connection_count(world, brain);
    graph->nodes = zox_malloc(graph->node_count * sizeof(*graph->nodes));
    graph->groups = zox_malloc(graph->node_count * sizeof(*graph->groups));
    graph->edges = graph->edge_count ? zox_malloc(graph->edge_count * sizeof(*graph->edges)) : NULL;
    if (!graph->nodes || !graph->groups || (graph->edge_count && !graph->edges)) {
        return 0;
    }
    const NeuralPrevious* previous = zox_get(brain, NeuralPrevious);
    int next_node = 0;
    int next_edge = 0;
    for (int i = 0; i < children.length; i++) {
        const entity e = children.value[i];
        const uint id = neural_child_slot(world, e, 1);
        if (id == UINT_MAX) {
            continue;
        }
        const NeuralNeurons* packed = zox_get(e, NeuralNeurons);
        const NeuralIncoming* incoming = zox_get(e, NeuralIncoming);
        const entity owner = packed ? e : brain;
        const NeuralConnections* edges = zox_get(owner, NeuralConnections);
        const NeuralTraces* traces = zox_get(owner, NeuralTraces);
        const int count = packed ? packed->length : 1;
        if (id != (uint) next_node || count > graph->node_count - next_node) {
            return 0;
        }
        const neural_group_kind kind = packed ? neural_cluster : zox_has(e, InputNeuron) ? neural_input
            : zox_has(e, OutputNeuron) ? neural_output : neural_individual;
        const int group = graph->group_count++;
        graph->groups[group] = (neural_edit_group) { { count, kind }, next_node };
        for (int j = 0; j < count; j++, next_node++) {
            const int2 range = packed ? (int2) { j ? packed->value[j - 1] : 0, packed->value[j] }
                : incoming ? incoming->value : (int2) { 0, 0 };
            graph->nodes[next_node].owner = group;
            graph->nodes[next_node].incoming.x = next_edge;
            int trace = 0;
            if (traces) {
                int end = traces->length;
                while (trace < end) {
                    const int middle = trace + (end - trace) / 2;
                    if (traces->value[middle].edge < range.x) {
                        trace = middle + 1;
                    } else {
                        end = middle;
                    }
                }
            }
            for (int k = range.x; k < range.y; k++) {
                neural_edit_edge edge = { .connection = neural_connection_at(edges, k) };
                edge.connection.source = neural_source_slot(edge.connection.source, previous);
                if (traces && trace < traces->length && traces->value[trace].edge == k) {
                    edge.plastic = 1;
                    edge.trace = traces->value[trace++].value;
                }
                graph->edges[next_edge++] = edge;
            }
            graph->nodes[next_node].incoming.y = next_edge;
        }
    }
    return next_node == graph->node_count && next_edge == graph->edge_count;
}

typedef struct {
    neural_edit action;
    int insert;
    int remove;
    int group;
    int destination;
    int edge;
} neural_edit_plan;

static int neural_remap_slot(neural_edit_plan plan, int slot) {
    return slot + (plan.insert >= 0 && slot >= plan.insert) - (plan.remove >= 0 && slot > plan.remove);
}

static byte neural_plan_edit(ecs* world, entity brain, const neural_edit_graph* graph,
    neural_edit action, neural_edit_plan* plan)
{
    const NeuralIdentities* ids = zox_get(brain, NeuralIdentities);
    *plan = (neural_edit_plan) { .action = action, .insert = -1, .remove = -1, .group = -1,
        .destination = neural_find_slot(ids, action.destination), .edge = -1 };
    if ((uint) action.kind > neural_split_connection ||
        (action.kind != neural_add_neuron && plan->destination < 0)) {
        return 0;
    }
    if (action.kind == neural_add_neuron || action.kind == neural_split_connection) {
        if (!zox_valid(action.cluster) || !zox_has(action.cluster, NeuralCluster) ||
            zox_get_parent(world, action.cluster) != brain) {
            return 0;
        }
        const uint first = neural_child_slot(world, action.cluster, 1);
        plan->group = graph->nodes[first].owner;
        plan->insert = first + graph->groups[plan->group].group.count;
    }
    if (action.kind == neural_add_neuron) {
        return 1;
    }
    const neural_edit_node node = graph->nodes[plan->destination];
    const neural_edit_group group = graph->groups[node.owner];
    if (group.group.kind == neural_input) {
        return 0;
    }
    if (action.kind == neural_remove_neuron) {
        if (group.group.kind != neural_cluster || group.group.count <= 1) {
            return 0;
        }
        const NeuralPrevious* previous = zox_get(brain, NeuralPrevious);
        const NeuralModulators* mods = zox_get(brain, NeuralModulators);
        for (int i = 0; mods && i < mods->length; i++) {
            const neural_modulator mod = mods->value[i];
            if (previous->value[mod.source].neuron == (uint) plan->destination ||
                (mod.target % 2 && mod.target / 2 == (uint) plan->destination)) {
                return 0;
            }
        }
        plan->remove = plan->destination;
    } else if (action.kind == neural_add_connection) {
        const uint source = action.connection.source;
        const int slot = neural_find_slot(ids, source & ~neural_delayed_bit);
        if (slot < 0 || (!(source & neural_delayed_bit) && slot >= plan->destination) ||
            !isfinite(action.connection.weight)) {
            return 0;
        }
        plan->action.connection.source = (source & neural_delayed_bit) | (uint) slot;
        for (int i = node.incoming.x; i < node.incoming.y; i++) {
            if (graph->edges[i].connection.source == plan->action.connection.source) {
                return 0;
            }
        }
    } else {
        if (action.ordinal >= (uint) (node.incoming.y - node.incoming.x)) {
            return 0;
        }
        plan->edge = node.incoming.x + action.ordinal;
        if (action.kind == neural_split_connection) {
            const uint source = graph->edges[plan->edge].connection.source;
            if (plan->insert > plan->destination) {
                plan->insert = plan->destination;
            }
            if (plan->insert < graph->groups[plan->group].first ||
                (!(source & neural_delayed_bit) && (int) source >= plan->insert)) {
                return 0;
            }
        }
    }
    return 1;
}

static size_t neural_edit_budget(ecs* world, entity brain, int nodes, int edges) {
    const NeuralMemory* memory = zox_get(brain, NeuralMemory);
    const NeuralModulators* mods = zox_get(brain, NeuralModulators);
    // Conservative upper bound for graph-owned data, old and new buffers,
    // construction descriptors, sparse activation settings (at most one per
    // neuron), alignment and per-owner array headers.
    return 1024 + (size_t) nodes * 256 + (size_t) edges * 128 +
        (size_t) (memory ? memory->length : 0) * 128 + (size_t) (mods ? mods->length : 0) * 128;
}
