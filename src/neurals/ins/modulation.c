// Find the range in the owning graph at construction. A cluster target
// must name its first neuron. Sensory values are supplied by the caller.
static int neural_mod_target_size(ecs* world, ordered_children children, uint target) {
    const byte cluster_target = (target & neural_mod_cluster_bit) != 0;
    const uint neuron = target & ~neural_mod_cluster_bit;
    for (int i = 0; i < children.length; i++) {
        const entity e = children.value[i];
        const uint first = zox_getv(e, NeuronId);
        if (first > neuron) {
            break;
        }
        const NeuralNeurons* cluster = zox_get(e, NeuralNeurons);
        if (cluster_target && cluster && first == neuron) {
            return cluster->length;
        }
        if (!cluster_target && neuron - first < (cluster ? (uint) cluster->length : 1u)) {
            return !zox_has(e, InputNeuron);
        }
    }
    return 0;
}

// Compiled targets sort by neuron ID, with a cluster target before its first
// packed neuron. Within a target, fix the order of addition across builds.
static int neural_compare_modulators(const void* a, const void* b) {
    const neural_modulator* left = a;
    const neural_modulator* right = b;
    if (left->target != right->target) {
        return left->target < right->target ? -1 : 1;
    }
    if (left->property != right->property) {
        return left->property < right->property ? -1 : 1;
    }
    if (left->source != right->source) {
        return left->source < right->source ? -1 : 1;
    }
    return (left->weight > right->weight) - (left->weight < right->weight);
}

static byte neural_mark_modulation(ecs* world, ordered_children children, uint* slots, uint neurons,
    const neural_modulator* mods, int mod_count)
{
    for (int i = 0; i < mod_count; i++) {
        const neural_modulator mod = mods[i];
        const uint target = mod.target & ~neural_mod_cluster_bit;
        if (mod.source >= neurons || target >= neurons || (uint) mod.property >= neural_mod_property_count ||
            !isfinite(mod.weight) ||
            (mod.property == neural_mod_attention && !(mod.target & neural_mod_cluster_bit))) {
            return 0;
        }
        const int count = neural_mod_target_size(world, children, mod.target);
        if (!count) {
            return 0;
        }
        slots[mod.source] = 1;
        if (mod.property == neural_mod_persistence) {
            for (int j = 0; j < count; j++) {
                slots[target + j] = 1;
            }
        }
    }
    return 1;
}

static byte neural_compile_modulators(ecs* world, entity brain, const uint* slots,
    const neural_modulator* mods, int mod_count)
{
    zox_add(brain, NeuralModulators);
    NeuralModulators* compiled = zox_getm(brain, NeuralModulators);
    initialize_NeuralModulators(compiled, mod_count);
    if (compiled->length != mod_count) {
        return 0;
    }
    for (int i = 0; i < mod_count; i++) {
        neural_modulator mod = mods[i];
        mod.source = slots[mod.source];
        const byte cluster = (mod.target & neural_mod_cluster_bit) != 0;
        mod.target = 2u * (mod.target & ~neural_mod_cluster_bit) + !cluster;
        compiled->value[i] = mod;
    }
    qsort(compiled->value, mod_count, sizeof(neural_modulator), neural_compare_modulators);
    return 1;
}
