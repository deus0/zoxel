static float neural_sum(const float* signals, const neural_connection* edges, int first, int end) {
    float value = 0;
    for (int i = first; i < end; i++) {
        value += signals[edges[i].source] * edges[i].weight;
    }
    return value;
}

static float neural_edge_signal(uint source, const float* signals, const neural_previous* previous) {
    return source & neural_delayed_bit ? previous[source & ~neural_delayed_bit].value : signals[source];
}

static uint neural_memory_id(neural_memory settings, const neural_previous* previous) {
    return settings.neuron & neural_delayed_bit ? previous[settings.neuron & ~neural_delayed_bit].neuron
        : settings.neuron;
}

static float neural_bounded_activation(double value) {
    return isnan(value) ? 0 : fmax(-neural_activation_limit, fmin(neural_activation_limit, value));
}

static float neural_activate(const float* signals, const neural_connection* edges, int first, int end,
    const NeuralPrevious* previous, const NeuralMemory* memory, int* config, uint neuron)
{
    if (!previous) {
        return neural_sum(signals, edges, first, end);
    }
    double sum = 0;
    for (int i = first; i < end; i++) {
        sum += (double) neural_edge_signal(edges[i].source, signals, previous->value) * edges[i].weight;
    }
    float threshold = 0;
    if (memory && *config < memory->length) {
        const neural_memory settings = memory->value[*config];
        if (neural_memory_id(settings, previous->value) == neuron) {
            if (settings.persistence > 0) {
                sum += (double) settings.persistence * previous->value[settings.neuron & ~neural_delayed_bit].value;
            }
            threshold = settings.threshold;
            (*config)++;
        }
    }
    const float activation = neural_bounded_activation(sum);
    return fabsf(activation) < threshold ? 0 : activation;
}

// Callers write individual inputs before evaluating and read outputs afterwards.
// The owner serializes input writes, evaluation and learning for each brain.
byte neural_evaluate(ecs* world, entity brain) {
    if (!zox_valid(brain) || !zox_has(brain, Brain)) {
        return 0;
    }
    const NeuralSignals* signals = zox_get(brain, NeuralSignals);
    const NeuralConnections* individual_edges = zox_get(brain, NeuralConnections);
    const NeuralPrevious* previous = zox_get(brain, NeuralPrevious);
    const NeuralMemory* memory = zox_get(brain, NeuralMemory);
    if (previous) {
        for (int i = 0; i < previous->length; i++) {
            neural_previous* slot = &previous->value[i];
            slot->value = signals->value[slot->neuron];
        }
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    uint next = 0;
    int config = 0;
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
                signals->value[next] = neural_activate(signals->value, edges->value, first, end,
                    previous, memory, &config, next);
                first = end;
            }
        } else {
            Signal* signal = zox_getm(e, Signal);
            if (!signal) {
                return 0;
            }
            const NeuralIncoming* incoming = zox_get(e, NeuralIncoming);
            if (incoming) {
                signal->value = neural_activate(signals->value, individual_edges->value,
                    incoming->value.x, incoming->value.y, previous, memory, &config, next);
            }
            signals->value[next++] = previous && !incoming ? neural_bounded_activation(signal->value) : signal->value;
        }
    }
    return next == (uint) signals->length;
}
