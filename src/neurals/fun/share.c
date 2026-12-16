// Called during setup or between batches. Compare each immutable block before
// sharing it. Identical blocks remain valid after either owner is deleted or edited.
byte neural_share_topology(ecs* world, entity brain, entity reference) {
#define neural_share_equal(T, Field, A, B) do { \
    T* destination = zox_getm(A, T); \
    const T* original = zox_get(B, T); \
    if (destination && original && destination->length == original->length && \
        destination->Field != original->Field && destination->length && \
        !memcmp(destination->Field, original->Field, destination->length * sizeof(*destination->Field))) { \
        neural_buffer_retain(original->Field); \
        neural_buffer_release(destination->Field); \
        destination->Field = original->Field; \
    } \
} while (0)
    if (world != zox_world_of(world) || !zox_valid(brain) || !zox_valid(reference) ||
        !zox_has(brain, Brain) || !zox_has(reference, Brain)) {
        return 0;
    }
    const ordered_children a = zox_get_ordered_children(world, brain);
    const ordered_children b = zox_get_ordered_children(world, reference);
    if (a.length != b.length) {
        return 0;
    }
    neural_share_equal(NeuralConnections, sources, brain, reference);
    neural_share_equal(NeuralMemory, value, brain, reference);
    neural_share_equal(NeuralModulators, value, brain, reference);
    neural_share_equal(NeuralActivations, value, brain, reference);
    for (int i = 0; i < a.length; i++) {
        neural_share_equal(NeuralNeurons, value, a.value[i], b.value[i]);
        neural_share_equal(NeuralConnections, sources, a.value[i], b.value[i]);
    }
    return 1;
#undef neural_share_equal
}
