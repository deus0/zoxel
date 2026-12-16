// Transform finite scores in place. Subtracting the largest ensures that
// every exponential is at most one and the denominator is at least one.
byte neural_softmax(float* values, int count) {
    if (!values || count <= 0 || !isfinite(values[0])) {
        return 0;
    }
    if (count == 2) {
        if (!isfinite(values[1])) {
            return 0;
        }
        const float a = values[0], b = values[1];
        values[0] = a >= b ? 1.0f : (float) exp((double) a - b);
        values[1] = b >= a ? 1.0f : (float) exp((double) b - a);
        const double total = (double) values[0] + values[1];
        values[0] /= total;
        values[1] /= total;
        return 1;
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
    if (!probabilities || count <= 0 || !neural_validate_tick(world, brain, count)) {
        return 0;
    }
    neural_evaluate_tick(world, brain, probabilities);
    return neural_softmax(probabilities, count);
}

// A cohort with the same output count can reuse its existing probability
// buffer. Collect logits with the graph hot, then normalize contiguous rows.
byte neural_action_probabilities_batch(ecs* world, const entity* brains, int population,
    float* probabilities, int actions)
{
    if (!brains || !probabilities || population <= 0 || actions <= 0 ||
        (size_t) population > SIZE_MAX / sizeof(float) / (size_t) actions) {
        return 0;
    }
    for (int i = 0; i < population; i++) {
        if (!neural_validate_tick(world, brains[i], actions)) {
            return 0;
        }
    }
    for (int i = 0; i < population; i++) {
        neural_evaluate_tick(world, brains[i], probabilities + (size_t) i * actions);
    }
    for (int i = 0; i < population; i++) {
        if (!neural_softmax(probabilities + (size_t) i * actions, actions)) {
            return 0;
        }
    }
    return 1;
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
