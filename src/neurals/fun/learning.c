// Bound the reverse pass as well as the final update. Accumulate products in
// double so even large finite signals and fixed weights cannot overflow.
static float neural_limit_credit(double value) {
    return value < -1024 ? -1024 : value < 1024 ? (float) value : 1024;
}

static void neural_backpropagate(const NeuralConnections* edges, int first, int end,
    const float* signals, float* gradients, float gradient, const NeuralTraces* traces,
    int* next_trace, float decay, const neural_previous* previous)
{
    for (int i = end - 1; i >= first; i--) {
        const neural_connection edge = neural_connection_at(edges, i);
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
    const NeuralPrevious* previous, const NeuralMemory* memory, int* config,
    const NeuralModulators* mods, const neural_modulation* cluster, const NeuralActivations* activations)
{
    float threshold = 0;
    if (*config >= 0) {
        const neural_memory settings = memory->value[*config];
        if (neural_memory_id(settings, previous->value) == id) {
            threshold = settings.threshold;
            (*config)--;
        }
    }
    float slope = 1;
    if (mods) {
        neural_modulation deltas = *cluster;
        neural_add_modulation(&deltas, mods, previous, 2u * id + 1);
        if (deltas.activation) {
            threshold = neural_mod_value(threshold, deltas.value[neural_mod_threshold], 0, neural_activation_limit);
            slope = neural_mod_value(1, deltas.value[neural_mod_sensitivity], 0, 4) *
                neural_mod_value(1, deltas.value[neural_mod_activity], 0, 1);
        }
    }
    const float value = signals[id];
    const float magnitude = fabsf(value);
    if (magnitude < threshold || magnitude >= neural_activation_limit) {
        return 0;
    }
    const neural_activation* setting = neural_activation_at(activations, id);
    if (setting) {
        slope *= neural_nonlinearity_slope(value, setting->kind);
    }
    return neural_limit_credit((double) slope * gradients[id]);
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
    const byte edited = zox_has(brain, NeuralGrowth);
    int output = 0;
    for (int i = 0; i < children.length; i++) {
        const entity e = children.value[i];
        if (zox_has(e, OutputNeuron)) {
            if (output == count) {
                return 0;
            }
            gradients[neural_child_slot(world, e, edited)] = (output == action) - probabilities[output];
            output++;
        }
    }
    if (output != count) {
        return 0;
    }
    const NeuralSchedule* schedule = zox_get(brain, NeuralSchedule);
    const NeuralActivations* activations = zox_get(brain, NeuralActivations);
    const NeuralPrevious* previous = zox_get(brain, NeuralPrevious);
    const NeuralMemory* memory = zox_get(brain, NeuralMemory);
    const NeuralModulators* mods = previous ? zox_get(brain, NeuralModulators) : NULL;
    const neural_previous* prior = previous ? previous->value : NULL;
    int config = memory ? memory->length - 1 : -1;
    int next_individual = traces ? traces->length - 1 : -1;
    for (int i = children.length - 1; i >= 0; i--) {
        const entity e = children.value[i];
        const uint id = neural_child_slot(world, e, edited);
        if (id == UINT_MAX) {
            continue;
        }
        const NeuralNeurons* neurons = zox_get(e, NeuralNeurons);
        if (neurons) {
            const NeuralTraces* cluster_traces = zox_get(e, NeuralTraces);
            const NeuralClusterSchedule* state = schedule ? zox_get(e, NeuralClusterSchedule) : NULL;
            if (state && !state->evaluated) {
                // Held activations are inputs to this tick, like a delayed edge.
                if (cluster_traces) {
                    for (int j = 0; j < cluster_traces->length; j++) {
                        cluster_traces->value[j].value *= decay;
                    }
                }
                if (memory) {
                    config = neural_memory_lower_bound(memory, prior, id) - 1;
                }
                continue;
            }
            const NeuralConnections* edges = zox_get(e, NeuralConnections);
            int next_cluster = cluster_traces ? cluster_traces->length - 1 : -1;
            neural_modulation cluster = { 0 };
            if (mods) {
                neural_add_modulation(&cluster, mods, previous, 2u * id);
            }
            for (int j = neurons->length - 1; j >= 0; j--) {
                const int first = j ? neurons->value[j - 1] : 0;
                const float gradient = neural_activation_gradient(id + j, signals->value, gradients,
                    previous, memory, &config, mods, &cluster, activations);
                neural_backpropagate(edges, first, neurons->value[j], signals->value,
                    gradients, gradient, cluster_traces, &next_cluster, decay, prior);
            }
        } else {
            const NeuralIncoming* incoming = zox_get(e, NeuralIncoming);
            if (incoming) {
                const neural_modulation ungrouped = { 0 };
                const float gradient = neural_activation_gradient(id, signals->value, gradients,
                    previous, memory, &config, mods, &ungrouped, activations);
                neural_backpropagate(individual_edges, incoming->value.x, incoming->value.y,
                    signals->value, gradients, gradient, traces, &next_individual, decay, prior);
            }
        }
    }
    return 1;
}

static void neural_reward_range(const NeuralConnections* edges, const NeuralTraces* traces,
    int* next, int end, float rate, float reward)
{
    const double scale = (double) rate * reward;
    for (; *next < traces->length && traces->value[*next].edge < end; (*next)++) {
        const neural_trace trace = traces->value[*next];
        if (scale != 0 && trace.value != 0) {
            float* weight = &edges->weights[trace.edge];
            const double result = *weight + scale * trace.value;
            *weight = result < -8 ? -8 : result < 8 ? (float) result : 8;
        }
    }
}

static void neural_reward_owner(ecs* world, entity owner, float rate, float reward) {
    const NeuralTraces* traces = zox_get(owner, NeuralTraces);
    if (traces && rate != 0) {
        const NeuralConnections* edges = zox_get(owner, NeuralConnections);
        int next = 0;
        neural_reward_range(edges, traces, &next, edges->length, rate, reward);
    }
}

static float neural_modulated_rate(const NeuralModulators* mods, const NeuralPrevious* previous,
    uint id, double cluster_rate, float baseline)
{
    neural_modulation deltas = { 0 };
    neural_add_modulation(&deltas, mods, previous, 2u * id + 1);
    return neural_mod_value(baseline, cluster_rate + deltas.value[neural_mod_rate], 0, 1);
}

static void neural_reward_modulated(ecs* world, entity brain, const NeuralModulators* mods,
    float base_rate, float reward)
{
    const NeuralPrevious* previous = zox_get(brain, NeuralPrevious);
    const NeuralConnections* individual = zox_get(brain, NeuralConnections);
    const NeuralTraces* individual_traces = zox_get(brain, NeuralTraces);
    const ordered_children children = zox_get_ordered_children(world, brain);
    int next_individual = 0;
    const byte edited = zox_has(brain, NeuralGrowth);
    for (int i = 0; i < children.length; i++) {
        const entity e = children.value[i];
        const NeuralTraces* traces = zox_get(e, NeuralTraces);
        if (traces) {
            const NeuralConnections* edges = zox_get(e, NeuralConnections);
            const NeuralNeurons* neurons = zox_get(e, NeuralNeurons);
            const uint first = neural_child_slot(world, e, edited);
            const NeuralLearningRate* rate = zox_get(e, NeuralLearningRate);
            neural_modulation cluster = { 0 };
            neural_add_modulation(&cluster, mods, previous, 2u * first);
            int next = 0;
            for (int j = 0; j < neurons->length && next < traces->length; j++) {
                if (traces->value[next].edge < neurons->value[j]) {
                    const float effective = neural_modulated_rate(mods, previous, first + j,
                        cluster.value[neural_mod_rate], rate ? rate->value : base_rate);
                    neural_reward_range(edges, traces, &next, neurons->value[j], effective, reward);
                }
            }
        } else if (individual_traces && next_individual < individual_traces->length) {
            const NeuralIncoming* incoming = zox_get(e, NeuralIncoming);
            if (incoming && individual_traces->value[next_individual].edge < incoming->value.y) {
                const float effective = neural_modulated_rate(mods, previous, neural_child_slot(world, e, edited), 0, base_rate);
                neural_reward_range(individual, individual_traces, &next_individual, incoming->value.y, effective, reward);
            }
        }
    }
}

void neural_apply_reward(ecs* world, entity brain, float reward) {
    if (!zox_valid(brain) || !zox_has(brain, NeuralGradients) || !isfinite(reward) || reward == 0) {
        return;
    }
    const NeuralLearningRate* rate = zox_get(brain, NeuralLearningRate);
    const float base_rate = rate ? rate->value : 0;
    const NeuralModulators* mods = zox_get(brain, NeuralModulators);
    if (mods) {
        neural_reward_modulated(world, brain, mods, base_rate, reward);
        return;
    }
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
