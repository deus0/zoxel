static float neural_sum(const float* signals, const neural_connection* edges, int first, int end) {
    float value = 0;
    for (int i = first; i < end; i++) {
        value += signals[edges[i].source] * edges[i].weight;
    }
    return value;
}

// Callers write individual inputs before evaluating and read outputs afterwards.
// The owner serializes input writes, evaluation and learning for each brain.
byte neural_evaluate(ecs* world, entity brain) {
    if (!zox_valid(brain) || !zox_has(brain, Brain)) {
        return 0;
    }
    const NeuralSignals* signals = zox_get(brain, NeuralSignals);
    const NeuralConnections* individual_edges = zox_get(brain, NeuralConnections);
    const ordered_children children = zox_get_ordered_children(world, brain);
    uint next = 0;
    for (int i = 0; i < children.length; i++) {
        const entity e = children.value[i];
        const NeuronId* id = zox_get(e, NeuronId);
        if (!id) {
            continue;
        }
        if (id->value != next || next >= (uint) signals->length) {
            return 0;
        }
        if (zox_has(e, NeuralCluster)) {
            const NeuralNeurons* neurons = zox_get(e, NeuralNeurons);
            const NeuralConnections* edges = zox_get(e, NeuralConnections);
            if (!neurons || !edges || (uint) neurons->length > (uint) signals->length - next) {
                return 0;
            }
            int first = 0;
            for (int j = 0; j < neurons->length; j++, next++) {
                const int end = neurons->value[j];
                signals->value[next] = neural_sum(signals->value, edges->value, first, end);
                first = end;
            }
        } else {
            Signal* signal = zox_getm(e, Signal);
            if (!signal) {
                return 0;
            }
            const NeuralIncoming* incoming = zox_get(e, NeuralIncoming);
            if (incoming) {
                signal->value = neural_sum(signals->value, individual_edges->value,
                    incoming->value.x, incoming->value.y);
            }
            signals->value[next++] = signal->value;
        }
    }
    return next == (uint) signals->length;
}
