// Transform finite scores in place. Subtracting the largest ensures that
// every exponential is at most one and the denominator is at least one.
byte neural_softmax(float* values, int count) {
    if (!values || count <= 0 || !isfinite(values[0])) {
        return 0;
    }
    float largest = values[0];
    for (int i = 1; i < count; i++) {
        if (!isfinite(values[i])) {
            return 0;
        }
        largest = fmaxf(largest, values[i]);
    }
    double total = 0;
    for (int i = 0; i < count; i++) {
        values[i] = exp((double) values[i] - largest);
        total += values[i];
    }
    for (int i = 0; i < count; i++) {
        values[i] /= total;
    }
    return 1;
}

// The caller supplies one slot per output, ordered by neuron ID.
byte neural_action_probabilities(ecs* world, entity brain, float* probabilities, int count) {
    if (!probabilities || count <= 0 || !neural_evaluate(world, brain)) {
        return 0;
    }
    int action = 0;
    const ordered_children children = zox_get_ordered_children(world, brain);
    for (int i = 0; i < children.length; i++) {
        const entity e = children.value[i];
        if (zox_has(e, OutputNeuron)) {
            if (action == count) {
                return 0;
            }
            probabilities[action++] = zox_getv(e, Signal);
        }
    }
    return action == count && neural_softmax(probabilities, count);
}

// Sample nonnegative finite weights with the caller's independent seed stream.
int neural_sample_action(const float* weights, int count, uint* seed) {
    if (!weights || !seed || count <= 0) {
        return -1;
    }
    int last = -1;
    double total = 0;
    for (int i = 0; i < count; i++) {
        if (!isfinite(weights[i]) || weights[i] < 0) {
            return -1;
        }
        if (weights[i] > 0) {
            last = i;
            total += weights[i];
        }
    }
    if (last < 0) {
        return -1;
    }
    const double target = total * (seed_next(seed) * (1.0 / 4294967296.0));
    double cumulative = 0;
    for (int i = 0; i < last; i++) {
        cumulative += weights[i];
        if (target < cumulative) {
            return i;
        }
    }
    return last;
}
