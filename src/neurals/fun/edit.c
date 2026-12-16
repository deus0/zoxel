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

static uint neural_source_slot(uint encoded, const NeuralPrevious* previous) {
    return encoded & neural_delayed_bit
        ? neural_delayed_bit | previous->value[encoded & ~neural_delayed_bit].neuron : encoded;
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
    // construction descriptors, alignment and per-owner array headers.
    return 1024 + (size_t) nodes * 256 + (size_t) edges * 128 +
        (size_t) (memory ? memory->length : 0) * 128 + (size_t) (mods ? mods->length : 0) * 128;
}

typedef struct {
    neural_group* groups;
    int* ends;
    neural_connection* edges;
    int* origin;
    neural_memory* memory;
    neural_modulator* mods;
    int nodes;
    int count;
} neural_edit_build;

static void neural_free_edit_build(neural_edit_build b) {
    zox_free(b.groups);
    zox_free(b.ends);
    zox_free(b.edges);
    zox_free(b.origin);
    zox_free(b.memory);
    zox_free(b.mods);
}

static void neural_emit_edge(neural_edit_build* b, neural_edit_plan plan, neural_connection edge, int origin) {
    edge.source = (edge.source & neural_delayed_bit) |
        (uint) neural_remap_slot(plan, edge.source & ~neural_delayed_bit);
    b->origin[b->count] = origin;
    b->edges[b->count++] = edge;
}

static entity neural_stage_edit(ecs* world, entity brain, const neural_edit_graph* graph,
    neural_edit_plan plan, neural_edit_build* b)
{
    const NeuralPrevious* previous = zox_get(brain, NeuralPrevious);
    const NeuralMemory* memory = zox_get(brain, NeuralMemory);
    const NeuralModulators* mods = zox_get(brain, NeuralModulators);
    const int old_memory_count = memory ? memory->length : 0;
    const int mod_count = mods ? mods->length : 0;
    b->nodes = graph->node_count + (plan.insert >= 0) - (plan.remove >= 0);
    const int capacity = graph->edge_count + (plan.edge >= 0 && plan.insert >= 0) +
        (plan.action.kind == neural_add_connection);
    b->groups = zox_malloc(graph->group_count * sizeof(*b->groups));
    b->ends = zox_malloc(b->nodes * sizeof(*b->ends));
    b->edges = capacity ? zox_malloc(capacity * sizeof(*b->edges)) : NULL;
    b->origin = capacity ? zox_malloc(capacity * sizeof(*b->origin)) : NULL;
    b->memory = old_memory_count ? zox_malloc(old_memory_count * sizeof(*b->memory)) : NULL;
    b->mods = mod_count ? zox_malloc(mod_count * sizeof(*b->mods)) : NULL;
    if (!b->groups || !b->ends || (capacity && (!b->edges || !b->origin)) ||
        (old_memory_count && !b->memory) || (mod_count && !b->mods)) {
        return 0;
    }
    for (int i = 0; i < graph->group_count; i++) {
        b->groups[i] = graph->groups[i].group;
    }
    if (plan.insert >= 0) {
        b->groups[plan.group].count++;
    }
    if (plan.remove >= 0) {
        b->groups[graph->nodes[plan.remove].owner].count--;
    }
    int node = 0;
    for (int i = 0; i <= graph->node_count; i++) {
        if (i == plan.insert) {
            if (plan.edge >= 0) {
                const neural_connection edge = { graph->edges[plan.edge].connection.source, 1 };
                neural_emit_edge(b, plan, edge, -1);
            }
            b->ends[node++] = b->count;
        }
        if (i == graph->node_count || i == plan.remove) {
            continue;
        }
        const int2 incoming = graph->nodes[i].incoming;
        for (int j = incoming.x; j < incoming.y; j++) {
            const neural_connection edge = graph->edges[j].connection;
            if (plan.remove >= 0 && (edge.source & ~neural_delayed_bit) == (uint) plan.remove) {
                continue;
            }
            if (j == plan.edge) {
                if (plan.insert >= 0) {
                    b->origin[b->count] = j;
                    b->edges[b->count++] = (neural_connection) { plan.insert, edge.weight };
                }
            } else {
                neural_emit_edge(b, plan, edge, j);
            }
        }
        if (plan.action.kind == neural_add_connection && plan.destination == i) {
            neural_emit_edge(b, plan, plan.action.connection, plan.action.plastic ? -2 : -1);
        }
        b->ends[node++] = b->count;
    }
    int memory_count = 0;
    for (int i = 0; i < old_memory_count; i++) {
        neural_memory settings = memory->value[i];
        const int old = neural_memory_id(settings, previous->value);
        if (old != plan.remove) {
            settings.neuron = neural_remap_slot(plan, old);
            b->memory[memory_count++] = settings;
        }
    }
    for (int i = 0; i < mod_count; i++) {
        neural_modulator mod = mods->value[i];
        mod.source = neural_remap_slot(plan, previous->value[mod.source].neuron);
        const int target = mod.target / 2;
        if (mod.target % 2) {
            mod.target = neural_remap_slot(plan, target);
        } else {
            const int group = graph->nodes[target].owner;
            int first = 0;
            for (int j = 0; j < group; j++) {
                first += b->groups[j].count;
            }
            mod.target = neural_mod_cluster_bit | (uint) first;
        }
        b->mods[i] = mod;
    }
    return spawn_neural_brain_with_modulation(world, b->groups, graph->group_count, b->ends,
        b->nodes, b->edges, b->count, b->memory, memory_count, b->mods, mod_count);
}

static byte neural_stage_traces(ecs* world, entity staged, const neural_edit_graph* graph,
    neural_edit_build b)
{
    int* slots = b.count ? zox_malloc(b.count * sizeof(*slots)) : NULL;
    if (b.count && !slots) {
        return 0;
    }
    const ordered_children children = zox_get_ordered_children(world, staged);
    int cluster_edge = 0;
    int individual_edge = 0;
    int individual_count = 0;
    // Build individual-owner trace slots first because packed ranges have
    // their own offsets and their own arrays.
    int node = 0;
    int edge = 0;
    for (int g = 0; g < graph->group_count; g++) {
        node += b.groups[g].count;
        const int end = b.ends[node - 1];
        if (b.groups[g].kind != neural_cluster) {
            for (; edge < end; edge++, individual_edge++) {
                const int origin = b.origin[edge];
                if (origin == -2 || (origin >= 0 && graph->edges[origin].plastic)) {
                    slots[individual_count++] = individual_edge;
                }
            }
        }
        edge = end;
    }
    if (individual_count && !neural_enable_plasticity(world, staged, slots, individual_count)) {
        zox_free(slots);
        return 0;
    }
    int individual_trace = 0;
    node = 0;
    edge = 0;
    for (int g = 0; g < graph->group_count; g++) {
        const int first = edge;
        node += b.groups[g].count;
        const int end = b.ends[node - 1];
        if (b.groups[g].kind == neural_cluster) {
            const entity cluster = children.value[g];
            cluster_edge = 0;
            for (int j = first; j < end; j++) {
                const int origin = b.origin[j];
                if (origin == -2 || (origin >= 0 && graph->edges[origin].plastic)) {
                    slots[cluster_edge++] = j - first;
                }
            }
            if (cluster_edge && !neural_enable_plasticity(world, cluster, slots, cluster_edge)) {
                zox_free(slots);
                return 0;
            }
            const NeuralTraces* traces = zox_get(cluster, NeuralTraces);
            for (int j = 0; j < cluster_edge; j++) {
                const int origin = b.origin[first + slots[j]];
                traces->value[j].value = origin >= 0 ? graph->edges[origin].trace : 0;
            }
        } else {
            const NeuralTraces* traces = zox_get(staged, NeuralTraces);
            for (int j = first; j < end; j++) {
                const int origin = b.origin[j];
                if (origin == -2 || (origin >= 0 && graph->edges[origin].plastic)) {
                    traces->value[individual_trace++].value = origin >= 0 ? graph->edges[origin].trace : 0;
                }
            }
        }
        edge = end;
    }
    zox_free(slots);
    return 1;
}

#define neural_transfer_array(target, staged, Type) { \
    if (zox_has(staged, Type)) { \
        zox_add(target, Type); \
        Type* source = zox_getm(staged, Type); \
        Type* destination = zox_getm(target, Type); \
        dispose_##Type(destination); \
        destination->value = source->value; \
        destination->length = source->length; \
        source->value = NULL; \
        source->length = 0; \
    } else { \
        zox_remove(target, Type); \
    } \
}

static void neural_transfer_edges(ecs* world, entity destination, entity staged) {
    NeuralConnections* source = zox_getm(staged, NeuralConnections);
    NeuralConnections* target = zox_getm(destination, NeuralConnections);
    dispose_NeuralConnections(target);
    *target = *source;
    *source = (NeuralConnections) { 0 };
}

static void neural_publish_edit(ecs* world, entity brain, entity staged, neural_edit_plan plan) {
    const ordered_children old_children = zox_get_ordered_children(world, brain);
    const ordered_children new_children = zox_get_ordered_children(world, staged);
    int next = 0;
    const NeuralScheduledClusters* scheduled = zox_get(brain, NeuralScheduledClusters);
    for (int i = 0; scheduled && i < scheduled->length; i++) {
        neural_scheduled_child(world, old_children, &scheduled->value[i]);
    }
    for (int i = 0; i < old_children.length; i++) {
        const entity child = old_children.value[i];
        const NeuronId* id = zox_get(child, NeuronId);
        if (!id) {
            continue;
        }
        const entity replacement = new_children.value[next++];
        const uint new_id = zox_getv(replacement, NeuronId);
        if (scheduled) {
            for (int j = 0; j < scheduled->length; j++) {
                if (scheduled->value[j].y == (uint) i) {
                    scheduled->value[j].x = new_id;
                    break;
                }
            }
        }
        if (id->value != new_id) {
            zox_setv(child, NeuralSlot, new_id);
        } else if (zox_has(child, NeuralSlot)) {
            zox_remove(child, NeuralSlot);
        }
        if (zox_has(child, NeuralCluster)) {
            neural_transfer_array(child, replacement, NeuralNeurons);
            neural_transfer_edges(world, child, replacement);
            neural_transfer_array(child, replacement, NeuralTraces);
        } else if (zox_has(child, NeuralIncoming)) {
            zox_getm(child, NeuralIncoming)->value = zox_getv(replacement, NeuralIncoming);
        }
    }
    // Copy survivors before releasing the previous graph.
    const NeuralSignals* old_signals = zox_get(brain, NeuralSignals);
    const NeuralSignals* new_signals = zox_get(staged, NeuralSignals);
    const NeuralPrevious* old_previous = zox_get(brain, NeuralPrevious);
    const NeuralPrevious* new_previous = zox_get(staged, NeuralPrevious);
    for (int i = 0; i < old_signals->length; i++) {
        if (i != plan.remove) {
            new_signals->value[neural_remap_slot(plan, i)] = old_signals->value[i];
        }
    }
    int prior = 0;
    for (int i = 0; old_previous && new_previous && i < old_previous->length; i++) {
        const neural_previous old = old_previous->value[i];
        if ((int) old.neuron == plan.remove) {
            continue;
        }
        const uint id = neural_remap_slot(plan, old.neuron);
        while (prior < new_previous->length && new_previous->value[prior].neuron < id) {
            prior++;
        }
        if (prior < new_previous->length && new_previous->value[prior].neuron == id) {
            new_previous->value[prior].value = old.value;
        }
    }
    neural_transfer_array(brain, staged, NeuralSignals);
    neural_transfer_edges(world, brain, staged);
    neural_transfer_array(brain, staged, NeuralPrevious);
    neural_transfer_array(brain, staged, NeuralMemory);
    neural_transfer_array(brain, staged, NeuralModulators);
    neural_transfer_array(brain, staged, NeuralTraces);
    neural_transfer_array(brain, staged, NeuralGradients);
}
#undef neural_transfer_array

// Immediate edges into a packed cluster do not change the execution order,
// the delayed snapshot, or any other owner's offsets. Stage only its arrays.
static int neural_edit_local(ecs* world, entity brain, neural_edit action) {
    const byte add = action.kind == neural_add_connection;
    if (!add && action.kind != neural_remove_connection) {
        return -1;
    }
    if (add && (action.connection.source & neural_delayed_bit)) {
        return -1;
    }
    const NeuralIdentities* ids = zox_get(brain, NeuralIdentities);
    const int destination = neural_find_slot(ids, action.destination);
    if (destination < 0) {
        return 0;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    entity cluster = 0;
    const NeuralNeurons* neurons = NULL;
    int row = 0;
    for (int i = 0; i < children.length; i++) {
        const entity e = children.value[i];
        const NeuralNeurons* packed = zox_get(e, NeuralNeurons);
        if (packed) {
            const int first = neural_child_slot(world, e, 1);
            if (destination >= first && destination - first < packed->length) {
                cluster = e;
                neurons = packed;
                row = destination - first;
                break;
            }
        }
    }
    if (!cluster) {
        return -1;
    }
    const NeuralConnections* old = zox_get(cluster, NeuralConnections);
    const NeuralTraces* old_traces = zox_get(cluster, NeuralTraces);
    const int first = row ? neurons->value[row - 1] : 0;
    const int end = neurons->value[row];
    int edge = end;
    int change = 1;
    if (add) {
        const int source = neural_find_slot(ids, action.connection.source);
        if (source < 0 || source >= destination || !isfinite(action.connection.weight)) {
            return 0;
        }
        action.connection.source = source;
        for (int i = first; i < end; i++) {
            if (old->sources[i] == (uint) source) {
                return 0;
            }
        }
    } else {
        if (action.ordinal >= (uint) (end - first)) {
            return 0;
        }
        edge = first + action.ordinal;
        if (old->sources[edge] & neural_delayed_bit) {
            return -1;
        }
        change = -1;
    }
    const int old_count = old_traces ? old_traces->length : 0;
    int trace = 0;
    while (trace < old_count && old_traces->value[trace].edge < edge) {
        trace++;
    }
    const byte drop = !add && trace < old_count && old_traces->value[trace].edge == edge;
    const byte insert = add && action.plastic;
    const int trace_count = old_count + insert - drop;
    const int gradient_count = insert && !zox_has(brain, NeuralGradients) ? ids->length : 0;
    NeuralConnections edges = { 0 };
    NeuralNeurons ranges = { 0 };
    NeuralTraces traces = { 0 };
    NeuralGradients gradients = { 0 };
    initialize_NeuralConnections(&edges, old->length + change);
    initialize_NeuralNeurons(&ranges, neurons->length);
    initialize_NeuralTraces(&traces, trace_count);
    initialize_NeuralGradients(&gradients, gradient_count);
    if (edges.length != old->length + change || ranges.length != neurons->length ||
        traces.length != trace_count || gradients.length != gradient_count) {
        dispose_NeuralConnections(&edges);
        dispose_NeuralNeurons(&ranges);
        dispose_NeuralTraces(&traces);
        dispose_NeuralGradients(&gradients);
        return 0;
    }
    for (int i = 0; i < neurons->length; i++) {
        ranges.value[i] = neurons->value[i] + (i >= row ? change : 0);
    }
    int next = 0;
    for (int i = 0; i < edges.length; i++) {
        if (add && i == edge) {
            neural_initialize_edge(&edges, i, action.connection);
        } else {
            next += !add && next == edge;
            neural_initialize_edge(&edges, i, neural_connection_at(old, next++));
        }
    }
    for (int i = 0, j = 0; i < trace_count; i++) {
        if (insert && i == trace) {
            traces.value[i] = (neural_trace) { edge, 0 };
        } else {
            j += drop && j == trace;
            traces.value[i] = old_traces->value[j++];
            if (traces.value[i].edge >= edge) {
                traces.value[i].edge += change;
            }
        }
    }
    NeuralConnections* live_edges = zox_getm(cluster, NeuralConnections);
    NeuralNeurons* live_ranges = zox_getm(cluster, NeuralNeurons);
    dispose_NeuralConnections(live_edges);
    *live_edges = edges;
    dispose_NeuralNeurons(live_ranges);
    *live_ranges = ranges;
    if (trace_count) {
        zox_add(cluster, NeuralTraces);
        NeuralTraces* live = zox_getm(cluster, NeuralTraces);
        dispose_NeuralTraces(live);
        live->value = traces.value;
        live->length = traces.length;
    } else if (drop) {
        zox_remove(cluster, NeuralTraces);
        byte any = zox_has(brain, NeuralTraces);
        for (int i = 0; i < children.length && !any; i++) {
            any = zox_has(children.value[i], NeuralTraces);
        }
        if (!any) {
            zox_remove(brain, NeuralGradients);
        }
    }
    if (gradient_count) {
        zox_add(brain, NeuralGradients);
        NeuralGradients* live = zox_getm(brain, NeuralGradients);
        live->value = gradients.value;
        live->length = gradients.length;
    }
    return 1;
}

// Apply at a caller-owned synchronization point between evaluation and
// learning cycles. The old graph stays live until staging has succeeded.
byte neural_edit_brain(ecs* world, entity brain, neural_edit action) {
    if (world != zox_world_of(world) || !zox_valid(brain) || !zox_has(brain, NeuralGrowth)) {
        return 0;
    }
    const NeuralGrowth settings = *zox_get(brain, NeuralGrowth);
    const int nodes = zox_get(brain, NeuralSignals)->length;
    const int edges = neural_connection_count(world, brain);
    const int added_nodes = action.kind == neural_add_neuron || action.kind == neural_split_connection;
    const int added_edges = action.kind == neural_add_connection || action.kind == neural_split_connection;
    if ((uint) (nodes + added_nodes) > settings.limits.neurons || (uint) (edges + added_edges) > settings.limits.connections ||
        neural_edit_budget(world, brain, nodes + added_nodes, edges + added_edges) > settings.limits.bytes ||
        (added_nodes && settings.next_id >= neural_delayed_bit) ||
        ((added_nodes || added_edges) && settings.grew &&
            settings.ticks - settings.last_added < settings.limits.interval)) {
        return 0;
    }
    const int local = neural_edit_local(world, brain, action);
    if (local >= 0) {
        if (local && added_edges) {
            NeuralGrowth* growth = zox_getm(brain, NeuralGrowth);
            growth->last_added = growth->ticks;
            growth->grew = 1;
        }
        return local;
    }
    neural_edit_graph graph = { 0 };
    neural_edit_build build = { 0 };
    neural_edit_plan plan;
    entity staged = 0;
    byte committed = 0;
    if (neural_read_edit_graph(world, brain, &graph) && neural_plan_edit(world, brain, &graph, action, &plan)) {
        staged = neural_stage_edit(world, brain, &graph, plan, &build);
        if (staged && neural_stage_traces(world, staged, &graph, build)) {
            NeuralIdentities identities = { 0 };
            initialize_NeuralIdentities(&identities, build.nodes);
            if (identities.length == build.nodes) {
                const NeuralIdentities* old = zox_get(brain, NeuralIdentities);
                for (int i = 0; i < old->length; i++) {
                    if (i != plan.remove) {
                        identities.value[neural_remap_slot(plan, i)] = old->value[i];
                    }
                }
                if (plan.insert >= 0) {
                    identities.value[plan.insert] = (neural_identity) { .id = settings.next_id };
                }
                neural_publish_edit(world, brain, staged, plan);
                NeuralIdentities* live = zox_getm(brain, NeuralIdentities);
                dispose_NeuralIdentities(live);
                live->value = identities.value;
                live->length = identities.length;
                NeuralGrowth* growth = zox_getm(brain, NeuralGrowth);
                growth->next_id += added_nodes;
                if (added_nodes || added_edges) {
                    growth->last_added = growth->ticks;
                    growth->grew = 1;
                }
                committed = 1;
            }
        }
    }
    if (staged) {
        zox_delete(staged);
    }
    neural_free_edit_build(build);
    neural_free_edit_graph(graph);
    return committed;
}
