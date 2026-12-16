// Bound the reverse pass as well as the final update. Accumulate products in
// double so even large finite signals and fixed weights cannot overflow.
static float neural_limit_credit(double value) {
    return fmax(-1024, fmin(1024, value));
}

static void neural_backpropagate(const neural_connection* edges, int first, int end,
    const float* signals, float* gradients, float gradient, const NeuralTraces* traces,
    int* next_trace, float decay, const neural_previous* previous)
{
    for (int i = end - 1; i >= first; i--) {
        const neural_connection edge = edges[i];
        if (*next_trace >= 0 && traces->value[*next_trace].edge == i) {
            neural_trace* trace = &traces->value[(*next_trace)--];
            trace->value = neural_limit_credit((double) decay * trace->value +
                (double) gradient * neural_edge_signal(edge.source, signals, previous));
        }
        if (!(edge.source & neural_delayed_bit)) {
            gradients[edge.source] = neural_limit_credit(gradients[edge.source] + (double) gradient * edge.weight);
        }
    }
}

// Saturation and a closed threshold block the same-tick gradient. Previous
// activations are treated as inputs to this tick, including persistence.
static float neural_activation_gradient(uint id, const float* signals, const float* gradients,
    const NeuralPrevious* previous, const NeuralMemory* memory, int* config)
{
    if (!previous) {
        return gradients[id];
    }
    float threshold = 0;
    if (*config >= 0) {
        const neural_memory settings = memory->value[*config];
        if (neural_memory_id(settings, previous->value) == id) {
            threshold = settings.threshold;
            (*config)--;
        }
    }
    const float magnitude = fabsf(signals[id]);
    return magnitude < threshold || magnitude >= neural_activation_limit ? 0 : gradients[id];
}

// Record the chosen action immediately after a successful probability pass.
// Trace decay advances once per recorded action; rewards don't consume traces.
byte neural_record_action(ecs* world, entity brain, const float* probabilities, int count, int action) {
    if (!zox_valid(brain) || !probabilities || action < 0 || action >= count) {
        return 0;
    }
    const NeuralGradients* scratch = zox_get(brain, NeuralGradients);
    if (!scratch) {
        return 0;
    }
    const NeuralSignals* signals = zox_get(brain, NeuralSignals);
    const NeuralConnections* individual_edges = zox_get(brain, NeuralConnections);
    const NeuralTraces* traces = zox_get(brain, NeuralTraces);
    const NeuralTraceDecay* decay_value = zox_get(brain, NeuralTraceDecay);
    const float decay = decay_value ? decay_value->value : 0;
    const ordered_children children = zox_get_ordered_children(world, brain);
    float* gradients = scratch->value;
    double total = 0;
    for (int i = 0; i < count; i++) {
        if (!(probabilities[i] >= 0 && probabilities[i] <= 1)) {
            return 0;
        }
        total += probabilities[i];
    }
    if (fabs(total - 1) > 0.00001 || probabilities[action] == 0) {
        return 0;
    }
    for (int i = 0; i < signals->length; i++) {
        if (!isfinite(signals->value[i])) {
            return 0;
        }
        gradients[i] = 0;
    }
    int output = 0;
    for (int i = 0; i < children.length; i++) {
        const entity e = children.value[i];
        if (zox_has(e, OutputNeuron)) {
            if (output == count) {
                return 0;
            }
            gradients[zox_getv(e, NeuronId)] = (output == action) - probabilities[output];
            output++;
        }
    }
    if (output != count) {
        return 0;
    }
    const NeuralPrevious* previous = zox_get(brain, NeuralPrevious);
    const NeuralMemory* memory = zox_get(brain, NeuralMemory);
    const neural_previous* prior = previous ? previous->value : NULL;
    int config = memory ? memory->length - 1 : -1;
    int next_individual = traces ? traces->length - 1 : -1;
    for (int i = children.length - 1; i >= 0; i--) {
        const entity e = children.value[i];
        const NeuronId* id = zox_get(e, NeuronId);
        if (!id) {
            continue;
        }
        const NeuralNeurons* neurons = zox_get(e, NeuralNeurons);
        if (neurons) {
            const NeuralConnections* edges = zox_get(e, NeuralConnections);
            const NeuralTraces* cluster_traces = zox_get(e, NeuralTraces);
            int next_cluster = cluster_traces ? cluster_traces->length - 1 : -1;
            for (int j = neurons->length - 1; j >= 0; j--) {
                const int first = j ? neurons->value[j - 1] : 0;
                const float gradient = neural_activation_gradient(id->value + j, signals->value, gradients,
                    previous, memory, &config);
                neural_backpropagate(edges->value, first, neurons->value[j], signals->value,
                    gradients, gradient, cluster_traces, &next_cluster, decay, prior);
            }
        } else {
            const NeuralIncoming* incoming = zox_get(e, NeuralIncoming);
            if (incoming) {
                const float gradient = neural_activation_gradient(id->value, signals->value, gradients,
                    previous, memory, &config);
                neural_backpropagate(individual_edges->value, incoming->value.x, incoming->value.y,
                    signals->value, gradients, gradient, traces, &next_individual, decay, prior);
            }
        }
    }
    return 1;
}

static void neural_reward_owner(ecs* world, entity owner, float rate, float reward) {
    const NeuralTraces* traces = zox_get(owner, NeuralTraces);
    if (!traces || rate == 0) {
        return;
    }
    const NeuralConnections* edges = zox_get(owner, NeuralConnections);
    const double scale = (double) rate * reward;
    for (int i = 0; i < traces->length; i++) {
        const neural_trace trace = traces->value[i];
        if (trace.value != 0) {
            neural_connection* edge = &edges->value[trace.edge];
            edge->weight = fmax(-8, fmin(8, edge->weight + scale * trace.value));
        }
    }
}

void neural_apply_reward(ecs* world, entity brain, float reward) {
    if (!zox_valid(brain) || !zox_has(brain, NeuralGradients) || !isfinite(reward) || reward == 0) {
        return;
    }
    const NeuralLearningRate* rate = zox_get(brain, NeuralLearningRate);
    const float base_rate = rate ? rate->value : 0;
    neural_reward_owner(world, brain, base_rate, reward);
    const ordered_children children = zox_get_ordered_children(world, brain);
    for (int i = 0; i < children.length; i++) {
        const entity e = children.value[i];
        if (zox_has(e, NeuralCluster)) {
            const NeuralLearningRate* local_rate = zox_get(e, NeuralLearningRate);
            neural_reward_owner(world, e, local_rate ? local_rate->value : base_rate, reward);
        }
    }
}

static void neural_clear_owner_traces(ecs* world, entity owner) {
    const NeuralTraces* traces = zox_get(owner, NeuralTraces);
    if (traces) {
        for (int i = 0; i < traces->length; i++) {
            traces->value[i].value = 0;
        }
    }
}

void neural_clear_traces(ecs* world, entity brain) {
    if (!zox_valid(brain) || !zox_has(brain, NeuralGradients)) {
        return;
    }
    neural_clear_owner_traces(world, brain);
    const ordered_children children = zox_get_ordered_children(world, brain);
    for (int i = 0; i < children.length; i++) {
        neural_clear_owner_traces(world, children.value[i]);
    }
}
