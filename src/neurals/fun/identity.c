// ECS neuron IDs never change. Only an edited graph needs an override for
// a child's dense execution slot.
static uint neural_child_slot(ecs* world, entity child, byte edited) {
    if (edited) {
        const NeuralSlot* slot = zox_get(child, NeuralSlot);
        if (slot) {
            return slot->value;
        }
    }
    const NeuronId* id = zox_get(child, NeuronId);
    return id ? id->value : UINT_MAX;
}

static int neural_find_slot(const NeuralIdentities* ids, uint stable) {
    for (int i = 0; i < ids->length; i++) {
        if (ids->value[i].id == stable) {
            return i;
        }
    }
    return -1;
}

static uint neural_source_slot(uint encoded, const NeuralPrevious* previous) {
    return encoded & neural_delayed_bit
        ? neural_delayed_bit | previous->value[encoded & ~neural_delayed_bit].neuron : encoded;
}
