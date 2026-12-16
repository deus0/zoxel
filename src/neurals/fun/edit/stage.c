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
    const entity staged = spawn_neural_brain_with_modulation(world, b->groups, graph->group_count, b->ends,
        b->nodes, b->edges, b->count, b->memory, memory_count, b->mods, mod_count);
    const NeuralActivations* source = zox_get(brain, NeuralActivations);
    if (!staged || !source) {
        return staged;
    }
    const int count = source->length - (plan.remove >= 0 && neural_activation_at(source, plan.remove));
    if (count) {
        zox_add(staged, NeuralActivations);
        NeuralActivations* target = zox_getm(staged, NeuralActivations);
        initialize_NeuralActivations(target, count);
        if (target->length != count) {
            zox_delete(staged);
            return 0;
        }
        source = zox_get(brain, NeuralActivations);
        int next = 0;
        for (int i = 0; i < source->length; i++) {
            neural_activation setting = source->value[i];
            if ((int) setting.neuron != plan.remove) {
                setting.neuron = neural_remap_slot(plan, setting.neuron);
                target->value[next++] = setting;
            }
        }
    }
    return staged;
}

// Count or copy the traces for this range of the flattened descriptor.
static int neural_stage_trace_range(const neural_edit_graph* graph, const int* origin,
    int count, int offset, neural_trace* output)
{
    int written = 0;
    for (int i = 0; i < count; i++) {
        const int old = origin[i];
        if (old == -2 || (old >= 0 && graph->edges[old].plastic)) {
            if (output) {
                output[written] = (neural_trace) { offset + i, old < 0 ? 0 : graph->edges[old].trace };
            }
            written++;
        }
    }
    return written;
}

static neural_trace* neural_stage_trace_array(ecs* world, entity owner, int count) {
    zox_add(owner, NeuralTraces);
    NeuralTraces* traces = zox_getm(owner, NeuralTraces);
    initialize_NeuralTraces(traces, count);
    return traces->value;
}

static byte neural_stage_traces(ecs* world, entity staged, const neural_edit_graph* graph,
    neural_edit_build build)
{
    if (!build.count) {
        return 1;
    }
    const ordered_children children = zox_get_ordered_children(world, staged);
    int individual = 0;
    int total = 0;
    int node = 0;
    int edge = 0;
    for (int g = 0; g < graph->group_count; g++) {
        node += build.groups[g].count;
        const int end = build.ends[node - 1];
        const int count = neural_stage_trace_range(graph, build.origin + edge, end - edge, 0, NULL);
        total += count;
        if (build.groups[g].kind != neural_cluster) {
            individual += count;
        } else if (count) {
            neural_trace* traces = neural_stage_trace_array(world, children.value[g], count);
            if (!traces) {
                return 0;
            }
            neural_stage_trace_range(graph, build.origin + edge, end - edge, 0, traces);
        }
        edge = end;
    }
    if (individual) {
        neural_trace* traces = neural_stage_trace_array(world, staged, individual);
        if (!traces) {
            return 0;
        }
        int offset = 0;
        node = 0;
        edge = 0;
        for (int g = 0; g < graph->group_count; g++) {
            node += build.groups[g].count;
            const int end = build.ends[node - 1];
            if (build.groups[g].kind != neural_cluster) {
                traces += neural_stage_trace_range(graph, build.origin + edge, end - edge, offset, traces);
                offset += end - edge;
            }
            edge = end;
        }
    }
    return !total || neural_prepare_gradients(world, staged);
}
