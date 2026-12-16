static void neural_transfer_edges(ecs* world, entity destination, entity staged) {
    NeuralConnections* source = zox_getm(staged, NeuralConnections);
    NeuralConnections* target = zox_getm(destination, NeuralConnections);
    dispose_NeuralConnections(target);
    *target = *source;
    *source = (NeuralConnections) { 0 };
}

static void neural_publish_edit(ecs* world, entity brain, entity staged, neural_edit_plan plan) {
#define neural_transfer_array(target, staged, Type) do { \
    if (zox_has(staged, Type)) { \
        zox_add(target, Type); \
        Type* source = zox_getm(staged, Type); \
        Type* destination = zox_getm(target, Type); \
        dispose_##Type(destination); \
        destination->value = source->value; \
        destination->length = source->length; \
        source->value = NULL; \
        source->length = 0; \
    } else { \
        zox_remove(target, Type); \
    } \
} while (0)
    const ordered_children old_children = zox_get_ordered_children(world, brain);
    const ordered_children new_children = zox_get_ordered_children(world, staged);
    int next = 0;
    const NeuralScheduledClusters* scheduled = zox_get(brain, NeuralScheduledClusters);
    for (int i = 0; scheduled && i < scheduled->length; i++) {
        neural_scheduled_child(world, old_children, &scheduled->value[i]);
    }
    for (int i = 0; i < old_children.length; i++) {
        const entity child = old_children.value[i];
        const NeuronId* id = zox_get(child, NeuronId);
        if (!id) {
            continue;
        }
        const entity replacement = new_children.value[next++];
        const uint new_id = zox_getv(replacement, NeuronId);
        if (scheduled) {
            for (int j = 0; j < scheduled->length; j++) {
                if (scheduled->value[j].y == (uint) i) {
                    scheduled->value[j].x = new_id;
                    break;
                }
            }
        }
        if (id->value != new_id) {
            zox_setv(child, NeuralSlot, new_id);
        } else if (zox_has(child, NeuralSlot)) {
            zox_remove(child, NeuralSlot);
        }
        if (zox_has(child, NeuralCluster)) {
            neural_transfer_array(child, replacement, NeuralNeurons);
            neural_transfer_edges(world, child, replacement);
            neural_transfer_array(child, replacement, NeuralTraces);
        } else if (zox_has(child, NeuralIncoming)) {
            zox_getm(child, NeuralIncoming)->value = zox_getv(replacement, NeuralIncoming);
        }
    }
    // Copy survivors before releasing the previous graph.
    const NeuralSignals* old_signals = zox_get(brain, NeuralSignals);
    const NeuralSignals* new_signals = zox_get(staged, NeuralSignals);
    const NeuralPrevious* old_previous = zox_get(brain, NeuralPrevious);
    const NeuralPrevious* new_previous = zox_get(staged, NeuralPrevious);
    for (int i = 0; i < old_signals->length; i++) {
        if (i != plan.remove) {
            new_signals->value[neural_remap_slot(plan, i)] = old_signals->value[i];
        }
    }
    int prior = 0;
    for (int i = 0; old_previous && new_previous && i < old_previous->length; i++) {
        const neural_previous old = old_previous->value[i];
        if ((int) old.neuron == plan.remove) {
            continue;
        }
        const uint id = neural_remap_slot(plan, old.neuron);
        while (prior < new_previous->length && new_previous->value[prior].neuron < id) {
            prior++;
        }
        if (prior < new_previous->length && new_previous->value[prior].neuron == id) {
            new_previous->value[prior].value = old.value;
        }
    }
    neural_transfer_array(brain, staged, NeuralSignals);
    neural_transfer_edges(world, brain, staged);
    neural_transfer_array(brain, staged, NeuralPrevious);
    neural_transfer_array(brain, staged, NeuralMemory);
    neural_transfer_array(brain, staged, NeuralModulators);
    neural_transfer_array(brain, staged, NeuralActivations);
    neural_transfer_array(brain, staged, NeuralTraces);
    neural_transfer_array(brain, staged, NeuralGradients);
#undef neural_transfer_array
}
