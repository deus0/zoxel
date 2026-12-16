// Incoming edges are grouped by destination. ends[id] is the exclusive end
// of that neuron's range. Smaller source IDs guarantee feed-forward order.
static byte neural_graph_valid(const neural_group* groups, int group_count,
    const int* ends, int neuron_count, const neural_connection* connections, int connection_count)
{
    if (!groups || group_count <= 0 || !ends || neuron_count <= 0 ||
        connection_count < 0 || (connection_count && !connections)) {
        return 0;
    }
    int id = 0;
    int edge = 0;
    for (int g = 0; g < group_count; g++) {
        const neural_group group = groups[g];
        if (group.count <= 0 || group.count > neuron_count - id ||
            group.kind < neural_input || group.kind > neural_cluster) {
            return 0;
        }
        for (int i = 0; i < group.count; i++, id++) {
            const int end = ends[id];
            if (end < edge || end > connection_count || (group.kind == neural_input && end != edge)) {
                return 0;
            }
            for (; edge < end; edge++) {
                if (connections[edge].source >= (uint) id || !isfinite(connections[edge].weight)) {
                    return 0;
                }
            }
        }
    }
    return id == neuron_count && edge == connection_count;
}

static byte spawn_neural_cluster(ecs* world, entity brain, uint first, int count,
    const int* ends, const neural_connection* connections, int edge, int edge_count)
{
    const entity e = zox_new();
    zox_add(e, NeuralCluster);
    zox_setv(e, NeuronId, first);
    zox_set_parent_non_fragment(world, e, brain);
    zox_add(e, NeuralNeurons);
    zox_add(e, NeuralConnections);
    NeuralNeurons* neurons = zox_getm(e, NeuralNeurons);
    NeuralConnections* edges = zox_getm(e, NeuralConnections);
    initialize_NeuralNeurons(neurons, count);
    initialize_NeuralConnections(edges, edge_count);
    if (neurons->length != count || edges->length != edge_count) {
        return 0;
    }
    for (int i = 0; i < count; i++) {
        neurons->value[i] = ends[first + i] - edge;
    }
    if (edge_count) {
        memcpy(edges->value, connections + edge, edge_count * sizeof(*connections));
    }
    return 1;
}

// Call during immediate ECS setup. The descriptors are copied into owned arrays.
entity spawn_neural_brain(ecs* world, const neural_group* groups, int group_count,
    const int* ends, int neuron_count, const neural_connection* connections, int connection_count)
{
    if (!neural_graph_valid(groups, group_count, ends, neuron_count, connections, connection_count)) {
        return 0;
    }
    const entity brain = zox_new();
    zox_add(brain, Brain);
    zox_add_ordered_children(brain);
    zox_add(brain, NeuralSignals);
    zox_add(brain, NeuralConnections);
    NeuralSignals* signals = zox_getm(brain, NeuralSignals);
    NeuralConnections* edges = zox_getm(brain, NeuralConnections);

    int id = 0;
    int edge = 0;
    int individual_edges = 0;
    for (int g = 0; g < group_count; g++) {
        id += groups[g].count;
        int end = ends[id - 1];
        if (groups[g].kind != neural_cluster) {
            individual_edges += end - edge;
        }
        edge = end;
    }
    initialize_NeuralSignals(signals, neuron_count);
    initialize_NeuralConnections(edges, individual_edges);
    if (signals->length != neuron_count || edges->length != individual_edges) {
        zox_delete(brain);
        return 0;
    }
    memset(signals->value, 0, neuron_count * sizeof(float));

    id = 0;
    edge = 0;
    int next_individual_edge = 0;
    for (int g = 0; g < group_count; g++) {
        const neural_group group = groups[g];
        if (group.kind == neural_cluster) {
            const int end = ends[id + group.count - 1];
            if (!spawn_neural_cluster(world, brain, id, group.count, ends, connections, edge, end - edge)) {
                zox_delete(brain);
                return 0;
            }
            id += group.count;
            edge = end;
            continue;
        }
        for (int i = 0; i < group.count; i++, id++) {
            const entity e = zox_new();
            zox_add(e, Neuron);
            zox_setv(e, NeuronId, id);
            zox_setv(e, Signal, 0);
            zox_set_parent_non_fragment(world, e, brain);
            if (group.kind == neural_input) {
                zox_add(e, InputNeuron);
                continue;
            }
            if (group.kind == neural_output) {
                zox_add(e, OutputNeuron);
            }
            const int end = ends[id];
            const int first = next_individual_edge;
            for (; edge < end; edge++) {
                edges->value[next_individual_edge++] = connections[edge];
            }
            zox_setv(e, NeuralIncoming, ((int2) { first, next_individual_edge }));
        }
    }
    return brain;
}
