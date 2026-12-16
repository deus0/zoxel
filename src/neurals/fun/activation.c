static const neural_activation* neural_activation_at(const NeuralActivations* activations, uint slot) {
    int first = 0;
    int end = activations ? activations->length : 0;
    while (first < end) {
        const int mid = first + (end - first) / 2;
        const neural_activation* setting = &activations->value[mid];
        if (setting->neuron == slot) {
            return setting;
        }
        if (setting->neuron < slot) {
            first = mid + 1;
        } else {
            end = mid;
        }
    }
    return NULL;
}

static int neural_compare_activations(const void* left, const void* right) {
    const uint a = ((const neural_activation*) left)->neuron;
    const uint b = ((const neural_activation*) right)->neuron;
    return (a > b) - (a < b);
}

// Replace the sparse settings on the immediate world between ticks. Callers
// evaluate again before learning from the newly configured activations.
byte neural_set_activations(ecs* world, entity brain, const neural_activation* settings, int count) {
    if (world != zox_world_of(world) || !zox_valid(brain) || !zox_has(brain, Brain) ||
        count < 0 || (count && !settings)) {
        return 0;
    }
    if (!count) {
        zox_remove(brain, NeuralActivations);
        return 1;
    }
    const NeuralSignals* signals = zox_get(brain, NeuralSignals);
    if (!signals || count > signals->length) {
        return 0;
    }
    const NeuralIdentities* ids = zox_get(brain, NeuralIdentities);
    const ordered_children children = zox_get_ordered_children(world, brain);
    NeuralActivations compiled = { 0 };
    initialize_NeuralActivations(&compiled, count);
    if (compiled.length != count) {
        return 0;
    }
    for (int i = 0; i < count; i++) {
        neural_activation setting = settings[i];
        const int slot = ids ? neural_find_slot(ids, setting.neuron)
            : setting.neuron < (uint) signals->length ? (int) setting.neuron : -1;
        if (slot < 0 || (uint) setting.kind > neural_activation_tanh || !isfinite(setting.bias)) {
            dispose_NeuralActivations(&compiled);
            return 0;
        }
        for (int j = 0; j < children.length; j++) {
            const entity e = children.value[j];
            if (zox_has(e, InputNeuron) && neural_child_slot(world, e, ids != NULL) == (uint) slot) {
                dispose_NeuralActivations(&compiled);
                return 0;
            }
        }
        setting.neuron = slot;
        compiled.value[i] = setting;
    }
    qsort(compiled.value, count, sizeof(*compiled.value), neural_compare_activations);
    for (int i = 1; i < count; i++) {
        if (compiled.value[i - 1].neuron == compiled.value[i].neuron) {
            dispose_NeuralActivations(&compiled);
            return 0;
        }
    }
    zox_add(brain, NeuralActivations);
    NeuralActivations* live = zox_getm(brain, NeuralActivations);
    dispose_NeuralActivations(live);
    *live = compiled;
    return 1;
}

static float neural_nonlinearity(float value, neural_activation_kind kind) {
    switch (kind) {
        case neural_activation_relu: return value > 0 ? value : 0;
        case neural_activation_tanh: return tanhf(value);
        default: return value;
    }
}

static float neural_nonlinearity_slope(float value, neural_activation_kind kind) {
    switch (kind) {
        case neural_activation_relu: return value > 0 ? 1 : 0;
        case neural_activation_tanh: return 1 - value * value;
        default: return 1;
    }
}
