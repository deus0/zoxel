// Structural plasticity is opt-in. Initial public IDs match the compiled
// layout. Subsequent edits keep a separate, monotonic ID for each survivor.
byte neural_enable_growth(ecs* world, entity brain, neural_growth_limits limits) {
    if (world != zox_world_of(world) || !zox_valid(brain) || !zox_has(brain, Brain) || zox_has(brain, BinaryBrain) ||
        zox_has(brain, NeuralGrowth) || !limits.interval || limits.interval > 65535 ||
        limits.neurons > 65535 || limits.connections > 1048576) {
        return 0;
    }
    const int nodes = zox_get(brain, NeuralSignals)->length;
    const int edges = neural_connection_count(world, brain);
    if ((uint) nodes > limits.neurons || (uint) edges > limits.connections ||
        neural_edit_budget(world, brain, nodes, edges) > limits.bytes) {
        return 0;
    }
    zox_add(brain, NeuralIdentities);
    NeuralIdentities* ids = zox_getm(brain, NeuralIdentities);
    initialize_NeuralIdentities(ids, nodes);
    if (ids->length != nodes) {
        zox_remove(brain, NeuralIdentities);
        return 0;
    }
    for (int i = 0; i < nodes; i++) {
        ids->value[i] = (neural_identity) { .id = i };
    }
    NeuralGrowth state = { .limits = limits, .next_id = nodes, .seed = limits.seed };
    zox_set_ptr(brain, NeuralGrowth, state);
    return 1;
}

byte neural_stable_signal(ecs* world, entity brain, uint neuron, float* value) {
    if (!zox_valid(brain) || !value) {
        return 0;
    }
    const NeuralIdentities* ids = zox_get(brain, NeuralIdentities);
    const int slot = ids ? neural_find_slot(ids, neuron) : -1;
    if (slot < 0) {
        return 0;
    }
    *value = zox_get(brain, NeuralSignals)->value[slot];
    return 1;
}

static byte neural_regulatory_source(const NeuralModulators* mods, const NeuralPrevious* previous, uint neuron) {
    for (int i = 0; mods && i < mods->length; i++) {
        if (previous->value[mods->value[i].source].neuron == neuron) {
            return 1;
        }
    }
    return 0;
}

// Automatic pruning requires low eligibility and either negligible weight
// or low activity on a weak edge. Keep an incoming edge per target.
static byte neural_choose_pruning(ecs* world, entity brain, neural_edit* edit) {
    const ordered_children children = zox_get_ordered_children(world, brain);
    const NeuralIdentities* ids = zox_get(brain, NeuralIdentities);
    const NeuralPrevious* previous = zox_get(brain, NeuralPrevious);
    const NeuralModulators* mods = zox_get(brain, NeuralModulators);
    for (int i = 0; i < children.length; i++) {
        const entity e = children.value[i];
        const NeuralNeurons* neurons = zox_get(e, NeuralNeurons);
        const NeuralTraces* traces = zox_get(e, NeuralTraces);
        if (!neurons || !traces) {
            continue;
        }
        const NeuralConnections* edges = zox_get(e, NeuralConnections);
        const uint first = neural_child_slot(world, e, 1);
        int destination = 0;
        for (int j = 0; j < traces->length; j++) {
            const neural_trace trace = traces->value[j];
            while (neurons->value[destination] <= trace.edge) {
                destination++;
            }
            const int begin = destination ? neurons->value[destination - 1] : 0;
            const neural_connection edge = neural_connection_at(edges, trace.edge);
            const uint source = neural_source_slot(edge.source, previous) & ~neural_delayed_bit;
            const float strength = fabsf(edge.weight);
            const byte inactive = ids->value[source].activity < 16 || ids->value[first + destination].activity < 16;
            if (neurons->value[destination] - begin > 1 && fabsf(trace.value) <= 0.01f &&
                (strength <= 0.001f || (inactive && strength <= 0.05f)) &&
                !neural_regulatory_source(mods, previous, first + destination)) {
                *edit = (neural_edit) { .kind = neural_remove_connection,
                    .destination = ids->value[first + destination].id, .ordinal = trace.edge - begin };
                return 1;
            }
        }
    }
    return 0;
}

// Reservoir sampling makes the choice deterministic without a candidate list.
static byte neural_choose_growth(ecs* world, entity brain, NeuralGrowth* growth, neural_edit* edit) {
    const ordered_children children = zox_get_ordered_children(world, brain);
    const NeuralIdentities* ids = zox_get(brain, NeuralIdentities);
    uint candidates = 0;
    for (int i = 0; i < children.length; i++) {
        const entity e = children.value[i];
        const NeuralNeurons* neurons = zox_get(e, NeuralNeurons);
        if (!neurons) {
            continue;
        }
        const NeuralConnections* edges = zox_get(e, NeuralConnections);
        const uint first = neural_child_slot(world, e, 1);
        int begin = 0;
        for (int j = 0; j < neurons->length; j++) {
            const int end = neurons->value[j];
            for (int k = 0; k < i; k++) {
                const entity input = children.value[k];
                if (!zox_has(input, InputNeuron) && !zox_has(input, Neuron)) {
                    continue;
                }
                const uint source = neural_child_slot(world, input, 1);
                if (ids->value[source].activity < 16) {
                    continue;
                }
                int edge = begin;
                while (edge < end && edges->sources[edge] != source) {
                    edge++;
                }
                if (edge == end && seed_next(&growth->seed) % ++candidates == 0) {
                    *edit = (neural_edit) { .kind = neural_add_connection,
                        .destination = ids->value[first + j].id, .connection = { ids->value[source].id, 0 },
                        .plastic = 1 };
                }
            }
            begin = end;
        }
    }
    return candidates != 0;
}

// Record one completed decision. Structural work is permitted only at the
// configured boundary, after this decision's evaluation and reward.
byte neural_growth_observe(ecs* world, entity brain, float performance) {
    if (world != zox_world_of(world) || !zox_valid(brain) || !(performance >= 0 && performance <= 1)) {
        return 0;
    }
    NeuralGrowth* growth = zox_getm(brain, NeuralGrowth);
    if (!growth) {
        return 0;
    }
    const NeuralIdentities* ids = zox_get(brain, NeuralIdentities);
    const NeuralSignals* signals = zox_get(brain, NeuralSignals);
    for (int i = 0; i < ids->length; i++) {
        neural_identity* id = &ids->value[i];
        const uint sample = fabsf(signals->value[i]) > 0.01f ? 255 : 0;
        id->activity = (7 * id->activity + sample + 4) / 8;
    }
    growth->window += performance;
    if (++growth->samples < growth->limits.interval) {
        return 0;
    }
    const float mean = growth->window / growth->samples;
    const byte stalled = growth->measured && mean < 0.95f && mean <= growth->performance + 0.025f;
    growth->performance = mean;
    growth->measured = 1;
    growth->samples = 0;
    growth->window = 0;
    neural_edit edit;
    if (stalled && neural_connection_count(world, brain) < (int) growth->limits.connections &&
        neural_choose_growth(world, brain, growth, &edit) && neural_edit_brain(world, brain, edit)) {
        return 1;
    }
    return neural_choose_pruning(world, brain, &edit) && neural_edit_brain(world, brain, edit);
}
