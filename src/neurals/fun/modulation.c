// The same sparse snapshot drives evaluation, credit and reward. Recompute
// target deltas when needed instead of storing mutable effective properties.
typedef struct {
    double value[neural_mod_property_count];
    byte activation;
} neural_modulation;

static int neural_mod_lower_bound(const NeuralModulators* mods, uint target) {
    int first = 0;
    int last = mods->length;
    while (first < last) {
        const int middle = first + (last - first) / 2;
        if (mods->value[middle].target < target) {
            first = middle + 1;
        } else {
            last = middle;
        }
    }
    return first;
}

static int neural_add_modulation_from(neural_modulation* deltas, const NeuralModulators* mods,
    const NeuralPrevious* previous, uint target, int next)
{
    while (next < mods->length && mods->value[next].target < target) {
        next++;
    }
    for (; next < mods->length && mods->value[next].target == target; next++) {
        const neural_modulator mod = mods->value[next];
        const double contribution = (double) previous->value[mod.source].value * mod.weight;
        deltas->value[mod.property] += contribution;
        deltas->activation |= contribution != 0 && mod.property != neural_mod_rate && mod.property != neural_mod_attention;
    }
    return next;
}

static void neural_add_modulation(neural_modulation* deltas, const NeuralModulators* mods,
    const NeuralPrevious* previous, uint target)
{
    neural_add_modulation_from(deltas, mods, previous, target, neural_mod_lower_bound(mods, target));
}

static float neural_mod_value(float baseline, double delta, float low, float high) {
    const double value = baseline + delta;
    return value < low ? low : value < high ? (float) value : high;
}

static float neural_retained_signal(const NeuralPrevious* previous, uint neuron) {
    int first = 0;
    int last = previous->length;
    while (first < last) {
        const int middle = first + (last - first) / 2;
        const uint id = previous->value[middle].neuron;
        if (id == neuron) {
            return previous->value[middle].value;
        }
        if (id < neuron) {
            first = middle + 1;
        } else {
            last = middle;
        }
    }
    return 0;
}
