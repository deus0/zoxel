// Incoming edges are grouped by destination. ends[id] is the exclusive end
// of that neuron's range. Smaller source IDs guarantee feed-forward order.
static byte neural_graph_valid(const neural_group* groups, int group_count,
    const int* ends, int neuron_count, const neural_connection* connections, int connection_count,
    const neural_memory* memory, int memory_count, byte* needs_previous)
{
    if (!groups || group_count <= 0 || !ends || neuron_count <= 0 ||
        connection_count < 0 || (connection_count && !connections) ||
        memory_count < 0 || (memory_count && !memory)) {
        return 0;
    }
    *needs_previous = memory_count != 0;
    int config = 0;
    for (int i = 0; i < memory_count; i++) {
        const neural_memory settings = memory[i];
        if (settings.neuron >= (uint) neuron_count || (i && settings.neuron <= memory[i - 1].neuron) ||
            !(settings.persistence >= 0 && settings.persistence <= 1) ||
            !(settings.threshold >= 0 && settings.threshold <= neural_activation_limit)) {
            return 0;
        }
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
            if (config < memory_count && memory[config].neuron == (uint) id) {
                if (group.kind == neural_input) {
                    return 0;
                }
                config++;
            }
            const int end = ends[id];
            if (end < edge || end > connection_count || (group.kind == neural_input && end != edge)) {
                return 0;
            }
            for (; edge < end; edge++) {
                const uint source = connections[edge].source;
                const byte delayed = (source & neural_delayed_bit) != 0;
                if ((source & ~neural_delayed_bit) >= (uint) (delayed ? neuron_count : id) ||
                    !isfinite(connections[edge].weight)) {
                    return 0;
                }
                *needs_previous |= delayed;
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
    for (int i = 0; i < edge_count; i++) {
        neural_initialize_edge(edges, i, connections[edge + i]);
    }
    return 1;
}

// Call during immediate ECS setup. The descriptors are copied into owned arrays.
entity spawn_neural_brain_with_modulation(ecs* world, const neural_group* groups, int group_count,
    const int* ends, int neuron_count, const neural_connection* connections, int connection_count,
    const neural_memory* memory, int memory_count, const neural_modulator* mods, int mod_count)
{
    if (world != zox_world_of(world) || mod_count < 0 || (mod_count && !mods)) {
        return 0;
    }
    byte needs_previous;
    if (!neural_graph_valid(groups, group_count, ends, neuron_count, connections, connection_count,
        memory, memory_count, &needs_previous)) {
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
                neural_initialize_edge(edges, next_individual_edge++, connections[edge]);
            }
            zox_setv(e, NeuralIncoming, ((int2) { first, next_individual_edge }));
        }
    }
    if ((needs_previous || mod_count) &&
        !neural_compile_memory(world, brain, neuron_count, memory, memory_count, mods, mod_count)) {
        zox_delete(brain);
        return 0;
    }
    return brain;
}

entity spawn_neural_brain_with_memory(ecs* world, const neural_group* groups, int group_count,
    const int* ends, int neuron_count, const neural_connection* connections, int connection_count,
    const neural_memory* memory, int memory_count)
{
    return spawn_neural_brain_with_modulation(world, groups, group_count, ends, neuron_count,
        connections, connection_count, memory, memory_count, NULL, 0);
}

entity spawn_neural_brain(ecs* world, const neural_group* groups, int group_count,
    const int* ends, int neuron_count, const neural_connection* connections, int connection_count)
{
    return spawn_neural_brain_with_memory(world, groups, group_count, ends, neuron_count,
        connections, connection_count, NULL, 0);
}
