// Configure in immediate setup. A cluster rate overrides the brain's rate.
byte neural_set_learning_rate(ecs* world, entity owner, float rate) {
    if (!zox_valid(owner) || !(rate >= 0 && rate <= 1) ||
        !(zox_has(owner, Brain) || zox_has(owner, NeuralCluster))) {
        return 0;
    }
    zox_setv(owner, NeuralLearningRate, rate);
    return 1;
}

byte neural_set_trace_decay(ecs* world, entity brain, float decay) {
    if (!zox_valid(brain) || !zox_has(brain, Brain) || !(decay >= 0 && decay < 1)) {
        return 0;
    }
    zox_setv(brain, NeuralTraceDecay, decay);
    return 1;
}

static byte neural_prepare_gradients(ecs* world, entity brain) {
    if (zox_has(brain, NeuralGradients)) {
        return 1;
    }
    const int neurons = zox_get(brain, NeuralSignals)->length;
    zox_add(brain, NeuralGradients);
    NeuralGradients* gradients = zox_getm(brain, NeuralGradients);
    initialize_NeuralGradients(gradients, neurons);
    if (gradients->length != neurons) {
        zox_remove(brain, NeuralGradients);
        return 0;
    }
    return 1;
}

// Install a sorted list of plastic edge slots once per destination owner.
byte neural_enable_plasticity(ecs* world, entity owner, const int* slots, int count) {
    if (world != zox_world_of(world) || !zox_valid(owner) || !slots || count <= 0 || zox_has(owner, NeuralTraces)) {
        return 0;
    }
    const entity brain = zox_has(owner, NeuralCluster) ? zox_get_parent(world, owner) : owner;
    if (!zox_valid(brain) || !zox_has(brain, Brain)) {
        return 0;
    }
    const NeuralSignals* signals = zox_get(brain, NeuralSignals);
    const NeuralConnections* edges = zox_get(owner, NeuralConnections);
    if (!signals || !edges || count > edges->length) {
        return 0;
    }
    for (int i = 0; i < count; i++) {
        if (slots[i] < 0 || slots[i] >= edges->length || (i && slots[i] <= slots[i - 1])) {
            return 0;
        }
    }
    zox_add(owner, NeuralTraces);
    NeuralTraces* traces = zox_getm(owner, NeuralTraces);
    initialize_NeuralTraces(traces, count);
    if (traces->length != count) {
        zox_remove(owner, NeuralTraces);
        return 0;
    }
    for (int i = 0; i < count; i++) {
        traces->value[i] = (neural_trace) { slots[i], 0 };
    }
    if (!neural_prepare_gradients(world, brain)) {
        zox_remove(owner, NeuralTraces);
        return 0;
    }
    return 1;
}
