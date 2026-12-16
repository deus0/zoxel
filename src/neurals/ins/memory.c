static void neural_mark_sources(const NeuralConnections* edges, uint* slots) {
    for (int i = 0; i < edges->length; i++) {
        const uint source = edges->value[i].source;
        if (source & neural_delayed_bit) {
            slots[source & ~neural_delayed_bit] = 1;
        }
    }
}

static void neural_index_sources(const NeuralConnections* edges, const uint* slots) {
    for (int i = 0; i < edges->length; i++) {
        neural_connection* edge = &edges->value[i];
        if (edge->source & neural_delayed_bit) {
            edge->source = neural_delayed_bit | slots[edge->source & ~neural_delayed_bit];
        }
    }
}

// Share a snapshot slot between all delayed edges from a neuron and any
// persistence on that neuron. The ID-to-slot map is only used at build time.
static byte neural_compile_memory(ecs* world, entity brain, int neurons,
    const neural_memory* memory, int memory_count, const neural_modulator* mods, int mod_count)
{
    uint* slots = zox_malloc(neurons * sizeof(*slots));
    if (!slots) {
        return 0;
    }
    memset(slots, 0, neurons * sizeof(*slots));
    const NeuralConnections* individual = zox_get(brain, NeuralConnections);
    const ordered_children children = zox_get_ordered_children(world, brain);
    if (!neural_mark_modulation(world, children, slots, neurons, mods, mod_count)) {
        zox_free(slots);
        return 0;
    }
    neural_mark_sources(individual, slots);
    for (int i = 0; i < children.length; i++) {
        const NeuralConnections* edges = zox_get(children.value[i], NeuralConnections);
        if (edges) {
            neural_mark_sources(edges, slots);
        }
    }
    for (int i = 0; i < memory_count; i++) {
        if (memory[i].persistence > 0) {
            slots[memory[i].neuron] = 1;
        }
    }
    int count = 0;
    for (int i = 0; i < neurons; i++) {
        count += slots[i] != 0;
    }
    zox_add(brain, NeuralPrevious);
    if (memory_count) {
        zox_add(brain, NeuralMemory);
    }
    NeuralPrevious* previous = zox_getm(brain, NeuralPrevious);
    NeuralMemory* settings = zox_getm(brain, NeuralMemory);
    initialize_NeuralPrevious(previous, count);
    if (settings) {
        initialize_NeuralMemory(settings, memory_count);
    }
    if (previous->length != count || (settings && settings->length != memory_count)) {
        zox_free(slots);
        return 0;
    }
    int next = 0;
    for (int i = 0; i < neurons; i++) {
        if (slots[i]) {
            slots[i] = next;
            previous->value[next++] = (neural_previous) { i, 0 };
        }
    }
    for (int i = 0; i < memory_count; i++) {
        settings->value[i] = memory[i];
        if (memory[i].persistence > 0) {
            settings->value[i].neuron = neural_delayed_bit | slots[memory[i].neuron];
        }
    }
    neural_index_sources(zox_get(brain, NeuralConnections), slots);
    for (int i = 0; i < children.length; i++) {
        const NeuralConnections* edges = zox_get(children.value[i], NeuralConnections);
        if (edges) {
            neural_index_sources(edges, slots);
        }
    }
    const byte ready = !mod_count || neural_compile_modulators(world, brain, slots, mods, mod_count);
    zox_free(slots);
    return ready;
}
