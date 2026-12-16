static void neural_zero_range(ecs* world, entity brain, uint first, uint count) {
    const NeuralSignals* signals = zox_get(brain, NeuralSignals);
    memset(signals->value + first, 0, count * sizeof(float));
    const NeuralPrevious* previous = zox_get(brain, NeuralPrevious);
    if (previous) {
        for (int i = 0; i < previous->length; i++) {
            neural_previous* state = &previous->value[i];
            if (state->neuron >= first && state->neuron - first < count) {
                state->value = 0;
            }
        }
    }
}

// Reset a brain, a cluster, or an individual neuron entity.
void neural_reset_state(ecs* world, entity owner) {
    if (!zox_valid(owner)) {
        return;
    }
    if (zox_has(owner, Brain)) {
        const NeuralSignals* signals = zox_get(owner, NeuralSignals);
        if (!signals) {
            return;
        }
        neural_zero_range(world, owner, 0, signals->length);
        NeuralSchedule* schedule = zox_getm(owner, NeuralSchedule);
        if (schedule) {
            schedule->cursor = 0;
            schedule->phase = 0;
        }
        const ordered_children children = zox_get_ordered_children(world, owner);
        for (int i = 0; i < children.length; i++) {
            const entity child = children.value[i];
            if (schedule) {
                neural_reset_cluster_schedule(zox_getm(child, NeuralClusterSchedule));
            }
            Signal* signal = zox_getm(child, Signal);
            if (signal) {
                signal->value = 0;
            }
        }
        return;
    }
    const uint id = neural_child_slot(world, owner, 1);
    const entity brain = zox_get_parent(world, owner);
    if (id == UINT_MAX || !zox_valid(brain) || !zox_has(brain, Brain)) {
        return;
    }
    const NeuralNeurons* cluster = zox_get(owner, NeuralNeurons);
    neural_zero_range(world, brain, id, cluster ? (uint) cluster->length : 1);
    if (cluster) {
        neural_reset_cluster_schedule(zox_getm(owner, NeuralClusterSchedule));
    }
    Signal* signal = zox_getm(owner, Signal);
    if (signal) {
        signal->value = 0;
    }
}

// Individual reset by stable ID, including neurons stored in clusters.
byte neural_reset_neuron(ecs* world, entity brain, uint neuron) {
    if (!zox_valid(brain) || !zox_has(brain, Brain)) {
        return 0;
    }
    const NeuralIdentities* ids = zox_get(brain, NeuralIdentities);
    if (ids) {
        const int slot = neural_find_slot(ids, neuron);
        if (slot < 0) {
            return 0;
        }
        neuron = slot;
    }
    const ordered_children children = zox_get_ordered_children(world, brain);
    for (int i = 0; i < children.length; i++) {
        const entity e = children.value[i];
        const uint id = neural_child_slot(world, e, ids != NULL);
        if (id == UINT_MAX || neuron < id) {
            continue;
        }
        const NeuralNeurons* cluster = zox_get(e, NeuralNeurons);
        if (cluster && neuron - id < (uint) cluster->length) {
            neural_zero_range(world, brain, neuron, 1);
            return 1;
        }
        if (!cluster && id == neuron) {
            neural_reset_state(world, e);
            return 1;
        }
    }
    return 0;
}
