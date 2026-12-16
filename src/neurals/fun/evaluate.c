static float neural_sum(const float* signals, const NeuralConnections* edges, int first, int end) {
    float value = 0;
    for (int i = first; i < end; i++) {
        value += signals[edges->sources[i]] * edges->weights[i];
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

static int neural_memory_lower_bound(const NeuralMemory* memory, const neural_previous* previous, uint neuron) {
    int first = 0;
    int last = memory->length;
    while (first < last) {
        const int mid = first + (last - first) / 2;
        if (neural_memory_id(memory->value[mid], previous) < neuron) {
            first = mid + 1;
        } else {
            last = mid;
        }
    }
    return first;
}

static float neural_bounded_activation(double value) {
    if (value > neural_activation_limit) {
        return neural_activation_limit;
    }
    if (value < -neural_activation_limit) {
        return -neural_activation_limit;
    }
    return isnan(value) ? 0 : (float) value;
}

typedef struct {
    const NeuralPrevious* previous;
    const NeuralMemory* memory;
    const NeuralModulators* mods;
    int memory_index;
    int mod_index;
} neural_activation_pass;

static float neural_activate(const float* signals, const NeuralConnections* edges, int first, int end,
    neural_activation_pass* pass, uint neuron, const neural_modulation* cluster)
{
    const NeuralPrevious* previous = pass->previous;
    if (!previous) {
        return neural_sum(signals, edges, first, end);
    }
    double sum = 0;
    for (int i = first; i < end; i++) {
        sum += (double) neural_edge_signal(edges->sources[i], signals, previous->value) * edges->weights[i];
    }
    float threshold = 0;
    float persistence = 0;
    const neural_previous* retained = NULL;
    if (pass->memory && pass->memory_index < pass->memory->length) {
        const neural_memory settings = pass->memory->value[pass->memory_index];
        if (neural_memory_id(settings, previous->value) == neuron) {
            persistence = settings.persistence;
            if (persistence > 0) {
                retained = &previous->value[settings.neuron & ~neural_delayed_bit];
            }
            threshold = settings.threshold;
            pass->memory_index++;
        }
    }
    double activity = 1;
    if (pass->mods) {
        neural_modulation deltas = *cluster;
        pass->mod_index = neural_add_modulation_from(&deltas, pass->mods, previous, 2u * neuron + 1, pass->mod_index);
        if (deltas.activation) {
            sum *= neural_mod_value(1, deltas.value[neural_mod_sensitivity], 0, 4);
            sum += neural_mod_value(0, deltas.value[neural_mod_excitation],
                -neural_activation_limit, neural_activation_limit);
            threshold = neural_mod_value(threshold, deltas.value[neural_mod_threshold], 0, neural_activation_limit);
            persistence = neural_mod_value(persistence, deltas.value[neural_mod_persistence], 0, 1);
            activity = neural_mod_value(1, deltas.value[neural_mod_activity], 0, 1);
        }
    }
    if (persistence > 0) {
        const float prior = retained ? retained->value : neural_retained_signal(previous, neuron);
        sum += (double) persistence * prior;
    }
    const float activation = neural_bounded_activation(activity * sum);
    return fabsf(activation) < threshold ? 0 : activation;
}

// Callers write individual inputs before evaluating and read outputs afterwards.
// The owner serializes input writes, evaluation and learning for each brain.
static byte neural_evaluate_tick(ecs* world, entity brain, float* outputs, int expected) {
    if (!zox_valid(brain) || !zox_has(brain, Brain)) {
        return 0;
    }
    const NeuralSignals* signals = zox_get(brain, NeuralSignals);
    const NeuralConnections* individual_edges = zox_get(brain, NeuralConnections);
    const NeuralPrevious* previous = zox_get(brain, NeuralPrevious);
    const NeuralMemory* memory = zox_get(brain, NeuralMemory);
    const NeuralModulators* mods = previous ? zox_get(brain, NeuralModulators) : NULL;
    if (previous) {
        for (int i = 0; i < previous->length; i++) {
            neural_previous* slot = &previous->value[i];
            slot->value = signals->value[slot->neuron];
        }
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    const NeuralScheduledClusters* registry = zox_get(brain, NeuralScheduledClusters);
    neural_schedule_plan plan = { 0 };
    if (registry) {
        plan = neural_plan_clusters(world, children, registry, zox_getm(brain, NeuralSchedule), mods, previous);
    }
    NeuralGrowth* growth = zox_getm(brain, NeuralGrowth);
    uint next = 0;
    int output = 0;
    neural_activation_pass pass = { .previous = previous, .memory = memory, .mods = mods };
    for (int i = 0; i < children.length; i++) {
        const entity e = children.value[i];
        const uint id = neural_child_slot(world, e, growth != NULL);
        if (id == UINT_MAX) {
            continue;
        }
        if (id != next || next >= (uint) signals->length) {
            return 0;
        }
        const NeuralNeurons* neurons = zox_get(e, NeuralNeurons);
        if (neurons) {
            if ((uint) neurons->length > (uint) signals->length - next) {
                return 0;
            }
            NeuralClusterSchedule* state = registry ? zox_getm(e, NeuralClusterSchedule) : NULL;
            if (state && !neural_run_cluster(e, state, &plan)) {
                next += neurons->length;
                if (memory) {
                    pass.memory_index = neural_memory_lower_bound(memory, previous->value, next);
                }
                if (mods) {
                    pass.mod_index = neural_mod_lower_bound(mods, 2u * next);
                }
                continue;
            }
            const NeuralConnections* edges = zox_get(e, NeuralConnections);
            if (!edges) {
                return 0;
            }
            neural_modulation cluster = { 0 };
            if (mods) {
                pass.mod_index = neural_add_modulation_from(&cluster, mods, previous, 2u * next, pass.mod_index);
            }
            int first = 0;
            for (int j = 0; j < neurons->length; j++, next++) {
                const int end = neurons->value[j];
                signals->value[next] = neural_activate(signals->value, edges, first, end,
                    &pass, next, &cluster);
                first = end;
            }
        } else {
            Signal* signal = zox_getm(e, Signal);
            if (!signal) {
                return 0;
            }
            const NeuralIncoming* incoming = zox_get(e, NeuralIncoming);
            if (incoming) {
                const neural_modulation ungrouped = { 0 };
                signal->value = neural_activate(signals->value, individual_edges,
                    incoming->value.x, incoming->value.y, &pass, next, &ungrouped);
            }
            signals->value[next++] = previous && !incoming ? neural_bounded_activation(signal->value) : signal->value;
            if (outputs && zox_has(e, OutputNeuron)) {
                if (output < expected) {
                    outputs[output] = signal->value;
                }
                output++;
            }
        }
    }
    if (next != (uint) signals->length) {
        return 0;
    }
    if (growth) {
        growth->ticks++;
    }
    return !outputs || output == expected;
}

byte neural_evaluate(ecs* world, entity brain) {
    return neural_evaluate_tick(world, brain, NULL, 0);
}
